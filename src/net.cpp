#include "net.hpp"

#include <algorithm>

#if defined(_WIN32)
#include <winsock2.h>
#include <ws2tcpip.h>
using sock_t = SOCKET;
#define CLOSESOCK closesocket
static void NetInit() { static bool done = false; if (!done) { WSADATA w; WSAStartup(MAKEWORD(2, 2), &w); done = true; } }
static void SetNonBlock(int fd) { u_long m = 1; ioctlsocket((SOCKET)fd, FIONBIO, &m); }
static bool WouldBlock() { int e = WSAGetLastError(); return e == WSAEWOULDBLOCK; }
#else
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
using sock_t = int;
#define CLOSESOCK close
static void NetInit() {}
static void SetNonBlock(int fd) { fcntl(fd, F_SETFL, fcntl(fd, F_GETFL, 0) | O_NONBLOCK); }
static bool WouldBlock() { return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR; }
#endif

static void NoDelay(int fd) { int one = 1; setsockopt((sock_t)fd, IPPROTO_TCP, TCP_NODELAY, (const char*)&one, sizeof(one)); }

void NetConn::Close() {
    if (fd_ >= 0) CLOSESOCK((sock_t)fd_);
    fd_ = -1;
    in_.clear(); out_.clear();
}

void NetConn::Send(uint8_t type, const std::vector<uint8_t>& payload) {
    if (fd_ < 0 || payload.size() > 60000) return;
    uint16_t len = (uint16_t)(payload.size() + 1);
    size_t o = out_.size();
    out_.resize(o + 3 + payload.size());
    std::memcpy(&out_[o], &len, 2);
    out_[o + 2] = type;
    if (!payload.empty()) std::memcpy(&out_[o + 3], payload.data(), payload.size());
    if (out_.size() > 4 * 1024 * 1024) Close();  // quem não lê é desconectado
}

void NetConn::Flush() {
    while (fd_ >= 0 && !out_.empty()) {
        int n = (int)send((sock_t)fd_, (const char*)out_.data(), (int)out_.size(), 0);
        if (n > 0) out_.erase(out_.begin(), out_.begin() + n);
        else if (n < 0 && WouldBlock()) return;
        else { Close(); return; }
    }
}

bool NetConn::Pump() {
    if (fd_ < 0) return false;
    uint8_t buf[8192];
    for (;;) {
        int n = (int)recv((sock_t)fd_, (char*)buf, sizeof(buf), 0);
        if (n > 0) in_.insert(in_.end(), buf, buf + n);
        else if (n == 0) { Close(); return false; }
        else if (WouldBlock()) break;
        else { Close(); return false; }
    }
    Flush();
    return fd_ >= 0;
}

bool NetConn::Pop(uint8_t& type, std::vector<uint8_t>& payload) {
    if (in_.size() < 3) return false;
    uint16_t len;
    std::memcpy(&len, in_.data(), 2);
    if (len == 0) { Close(); return false; }
    if (in_.size() < (size_t)len + 2) return false;
    type = in_[2];
    payload.assign(in_.begin() + 3, in_.begin() + 2 + len);
    in_.erase(in_.begin(), in_.begin() + 2 + len);
    return true;
}

bool NetConn::Connect(const std::string& host, int port, NetConn& out, int timeoutMs) {
    NetInit();
    struct addrinfo hints {};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    struct addrinfo* res = nullptr;
    if (getaddrinfo(host.c_str(), std::to_string(port).c_str(), &hints, &res) != 0 || !res) return false;
    sock_t s = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (s == (sock_t)-1) { freeaddrinfo(res); return false; }
    SetNonBlock((int)s);
    int r = connect(s, res->ai_addr, (int)res->ai_addrlen);
    freeaddrinfo(res);
    if (r != 0 && !WouldBlock()
#if !defined(_WIN32)
        && errno != EINPROGRESS
#endif
    ) { CLOSESOCK(s); return false; }
    fd_set wf; FD_ZERO(&wf); FD_SET(s, &wf);
    struct timeval tv { timeoutMs / 1000, (timeoutMs % 1000) * 1000 };
    if (select((int)s + 1, nullptr, &wf, nullptr, &tv) <= 0) { CLOSESOCK(s); return false; }
    int err = 0; socklen_t el = sizeof(err);
    getsockopt(s, SOL_SOCKET, SO_ERROR, (char*)&err, &el);
    if (err != 0) { CLOSESOCK(s); return false; }
    NoDelay((int)s);
    out.Close();
    out.fd_ = (int)s;
    return true;
}

bool NetServer::Listen(int port) {
    NetInit();
    Close();
    sock_t s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == (sock_t)-1) return false;
    int one = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&one, sizeof(one));
    struct sockaddr_in a {};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    a.sin_port = htons((uint16_t)port);
    if (bind(s, (struct sockaddr*)&a, sizeof(a)) != 0 || listen(s, 4) != 0) { CLOSESOCK(s); return false; }
    SetNonBlock((int)s);
    fd_ = (int)s;
    return true;
}

bool NetServer::Accept(NetConn& out) {
    if (fd_ < 0) return false;
    sock_t c = accept((sock_t)fd_, nullptr, nullptr);
    if (c == (sock_t)-1) return false;
    SetNonBlock((int)c);
    NoDelay((int)c);
    out.Close();
    out.fd_ = (int)c;
    return true;
}

void NetServer::Close() { if (fd_ >= 0) CLOSESOCK((sock_t)fd_); fd_ = -1; }
