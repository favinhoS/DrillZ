// Co-op em rede local (zumbis): o host manda na IA e nas ondas; os clientes mandam posição e acertos.
// (O HTML usa PeerJS; aqui é TCP direto por IP:porta.)
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "character.hpp"
#include "map_sf.hpp"
#include "net.hpp"
#include "raylib.h"
#include "zombies.hpp"

struct LocalState {
    float x = 0, y = 0, z = 0, yaw = 0, speed = 0, hp = 100;
    bool crouch = false, dead = false;
};

class MpSystem {
public:
    enum Role { kOff, kHost, kClient };
    static constexpr int kPort = 7777, kMaxClients = 3;
    struct Remote {
        int id = 0;
        std::string name;
        float x = 0, y = 0, z = 0, yaw = 0, speed = 0, hp = 100;
        float nx = 0, ny = 0, nz = 0, nyaw = 0;  // alvo da interpolação
        bool crouch = false, dead = false, init = false;
        float sm = 0, cb = 0, dw = 0, deadT = 0, tIdle = 0, tWalk = 0, tRun = 0, tCrI = 0, tCrW = 0;
    };

    bool Load(const std::string& playerDir, const MapSF& map);
    void Unload();
    bool StartHost(int port, const std::string& name);
    bool StartJoin(const std::string& host, int port, const std::string& name);
    void Stop();

    Role role() const { return role_; }
    bool connected() const { return role_ == kHost || welcomed_; }
    bool failed() const { return failed_; }
    int myId() const { return myId_; }
    std::string status() const;
    int peers() const;
    const std::vector<Remote>& remotes() const { return remotes_; }

    void Update(float dt, ZombieSystem& zs, const LocalState& me);
    void Draw();
    void DrawLabels(const Camera3D& cam) const;

    std::function<void(float dm, float kx, float kz)> onHurt;  // o host avisa que um zumbi te acertou
    std::function<void(float t)> onBile;
    std::function<void(const std::string&)> onToast;

private:
    enum Msg : uint8_t { kHello = 1, kWelcome, kPState, kPlayers, kZombies, kZHit, kZPush, kHurt, kBile, kFull };
    struct Peer {
        NetConn c;
        int id = 0;
        bool ready = false;
        Remote r;
    };
    void HostUpdate(float dt, ZombieSystem& zs, const LocalState& me);
    void ClientUpdate(float dt, ZombieSystem& zs, const LocalState& me);
    void WritePlayers(ByteWriter& w, const LocalState& me, int exceptId) const;
    void ReadPlayers(ByteReader& r);
    void DrawOne(Remote& r);

    Role role_ = kOff;
    bool failed_ = false, welcomed_ = false, loaded_ = false;
    int myId_ = 0;
    std::string name_;
    NetServer server_;
    NetConn conn_;  // cliente -> host
    std::vector<std::unique_ptr<Peer>> peers_;
    std::vector<Remote> remotes_;  // o que desenhar (cliente: host + outros; host: clientes)
    float sendT_ = 0;
    int nextId_ = 1;
    const MapSF* map_ = nullptr;
    Character ch_;
    int cIdle_ = -1, cWalk_ = -1, cRun_ = -1, cCrI_ = -1, cCrW_ = -1, cDie_ = -1;
    std::vector<float> weights_, times_;
};
