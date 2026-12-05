// Rede mínima para o co-op: TCP não bloqueante com mensagens [u16 tamanho][u8 tipo][dados] (Windows, Linux, macOS e Android).
#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

struct ByteWriter {
    std::vector<uint8_t> b;
    template <class T> void Put(T v) { size_t o = b.size(); b.resize(o + sizeof(T)); std::memcpy(&b[o], &v, sizeof(T)); }
    void PutStr(const std::string& s) { Put<uint8_t>((uint8_t)std::min<size_t>(s.size(), 255)); b.insert(b.end(), s.begin(), s.begin() + std::min<size_t>(s.size(), 255)); }
};
struct ByteReader {
    const std::vector<uint8_t>& b;
    size_t o = 0;
    bool ok = true;
    explicit ByteReader(const std::vector<uint8_t>& v) : b(v) {}
    template <class T> T Get() { T v{}; if (o + sizeof(T) > b.size()) { ok = false; return v; } std::memcpy(&v, &b[o], sizeof(T)); o += sizeof(T); return v; }
    std::string GetStr() { uint8_t n = Get<uint8_t>(); if (o + n > b.size()) { ok = false; return {}; } std::string s((const char*)&b[o], n); o += n; return s; }
};

class NetConn {
public:
    NetConn() = default;
    NetConn(const NetConn&) = delete;
    NetConn& operator=(const NetConn&) = delete;
    NetConn(NetConn&& o) noexcept { *this = std::move(o); }
    NetConn& operator=(NetConn&& o) noexcept { Close(); fd_ = o.fd_; in_ = std::move(o.in_); out_ = std::move(o.out_); o.fd_ = -1; return *this; }
    ~NetConn() { Close(); }

    bool Open() const { return fd_ >= 0; }
    void Close();
    void Send(uint8_t type, const std::vector<uint8_t>& payload);
    void Flush();                                         // escreve o que der
    bool Pump();                                          // lê o que chegou; false se a conexão caiu
    bool Pop(uint8_t& type, std::vector<uint8_t>& payload);  // próxima mensagem completa

    static bool Connect(const std::string& host, int port, NetConn& out, int timeoutMs = 3000);
    int fd_ = -1;

private:
    std::vector<uint8_t> in_, out_;
};

class NetServer {
public:
    ~NetServer() { Close(); }
    bool Listen(int port);
    bool Accept(NetConn& out);  // true se alguém conectou
    void Close();
    bool Open() const { return fd_ >= 0; }

private:
    int fd_ = -1;
};
