// Modo zumbi do Drill Z (marco 5): porte de ZT / zModel / zClip / zPick / zAnim / zHostTick / zDamage /
// startWave / spawnZ / vômito do boomer / empurrão / golpe corpo a corpo do HTML original.
// Uma só pessoa (sem rede): o jogador é sempre o único alvo.
#pragma once
#include <algorithm>
#include <functional>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

#include "bone_ik.hpp"
#include "hit_react.hpp"
#include "map_sf.hpp"
#include "math3d.hpp"
#include "peoplenav.hpp"
#include "raylib.h"
#include "vehicle.hpp"

struct ZType {
    char c;
    float hp, sp, wsp, dm, cd, wu, sc, sight, fov, hh;
    std::vector<std::string> mdl;
    const char* nm;
    Color col;
    unsigned tint;  // 0xRRGGBB (0xffffff = sem tinta)
};

struct ZAct {
    int clip = -1;
    float t = 0, ts = 1;
    bool once = false, done = false;
};

struct ZPick {
    std::string name;
    bool once = false;
    float ts = 1, f = 0.18f;
};

struct Zombie {
    int id = 0;
    char t = 'w';
    float x = 0, z = 0, px = 0, pz = 0, yaw = 0, tyaw = 0, hy = 0;
    float hp = 1, cd = 1, dt = 0;
    bool d = false;
    float stk = 0, stx = 0, stz = 0;
    int side = 0;
    float sideT = 0;
    int st = 0, dk = 0, hit = 4;
    bool al = true, calm = false;
    float alT = 0, alD = -1, wT = 0, wx = 0, wz = 0, lt = 0;
    bool sn = false;
    float atk = 0, stg = 0;
    bool hasPj = false;
    float pjT = 0, pjDur = 0, pjSx = 0, pjSz = 0, pjEx = 0, pjEz = 0;
    float pcd = 3, vcd = 3, scr = 0, vom = 0, rage = 0, rise = 0;
    bool fk = false, rv = false, boom = false;
    float pvx = 0, pvz = 0;
    float nx = 0, nz = 0, nyaw = 0;  // posição/giro vindos da rede (modo cliente)
    bool hasNet = false;
    // navegação (navWp do JS)
    std::vector<XZ> np;
    int ni = 1, nbk = 0;
    float ngx = 0, ngz = 0, nrt = 0, nct = 0, nlt = 0, nst = 0, nsx = 0, nsz = 0, nwg = 0, nwx = 0, nwz = 0;
    bool nlos = false, nHasS = false;
    // animação
    int model = 0;
    float sc = 1, sm = 0, vt = 0, vacc = 0;
    int ls = -1, sa = 0;
    std::string lastClip;
    ZAct cur, prev;
    float fadeT = 0, fadeD = 0;
    V3 head{};
    HR::State rx;           // reação a tiro (hit_react.hpp): tronco dobra, mão no ferimento, cambaleio antes de cair
    int hitDir = 0;         // de onde veio o golpe: 0 frente, 1 costas, 2 lado esquerdo, 3 lado direito
    bool rxRestart = false; // reinicia o clipe de dor no próximo tiro
};

class ZombieSystem {
public:
    bool Load(const std::string& assetsRoot, const MapSF& map);  // depois de InitWindow
    void Unload();
    void Reset(const std::string& msg);  // zera horda e onda (resetZ)

    // chamar uma vez por quadro antes do resto: posição do alvo (jogador)
    struct Target { int id = 0; float x = 0, z = 0; bool dead = false; };
    void SetTarget(float x, float z, bool dead) {  // jogador local = alvo 0
        tx_ = x; tz_ = z; tdead_ = dead;
        if (tg_.empty()) tg_.push_back({});
        tg_[0] = {0, x, z, dead};
    }
    void SetRemoteTargets(const std::vector<Target>& r);  // jogadores remotos (ids >= 1), só no host

    // ---- rede (co-op): o host manda na IA, o cliente só desenha e relata acertos ----
    void AddBile(float t) { bileT_ = std::max(bileT_, t); }
    void SetClientMode(bool c) { client_ = c; }
    bool clientMode() const { return client_; }
    struct Snap { int id = 0; char t = 'w'; float x = 0, z = 0, hy = 0; int st = 0, dk = 0; uint8_t flags = 0; };  // flags: 1 morto, 2 finge de morto, 4 explodiu
    void ExportSnapshot(std::vector<Snap>& out) const;
    void ApplySnapshot(const std::vector<Snap>& s);
    bool DamageById(int id, float dmg, bool head, int shooterId);  // host: acerto relatado por um cliente
    void SetShooter(int id);                                       // quem atirou (empurrão/ammo)
    std::function<void(int id, float dm, float kx, float kz)> onHurtRemote;
    std::function<void(int id, float t)> onBileRemote;
    std::function<void(int id, float dmg, bool head)> onClientHit;  // cliente -> host
    std::function<void(float x, float z, float yaw)> onClientPush;  // cliente -> host
    void Update(float dt, const CarSystem* cars);
    void Draw(const Camera3D& cam, float time);            // dentro de BeginMode3D
    void DrawLabels(const Camera3D& cam) const;            // depois de EndMode3D (nomes dos especiais)

    // acertos
    bool BulletHit(const V3& p, float dmg);                              // zomHit do JS
    void MeleeHit(float px, float pz, float yaw, float rng, float dmg);  // meleeHit do JS (parte dos zumbis)
    void PushAt(float px, float pz, float yaw);                          // zPushAt do JS
    void Noise(float x, float z, float r) { ZNoise(x, z, r); }

    // estado para o HUD
    int wave = 0, left = 0, cd = 0, kills = 0, pts = 0;
    float bile() const { return bileT_; }
    bool enabled = true;  // desligado no modo soldados
    std::function<void()> onBoom;
    float shake = 0;  // tremor de câmera pedido (decai sozinho)
    struct Feed { std::string s; float t; };
    std::vector<Feed> feed;
    int AliveCount() const;

    // ligações com o jogo
    std::function<void(float dmg, float kx, float kz)> onHurt;  // dano no jogador (kx/kz = empurrão)
    std::function<void(bool head)> onKill;

    const std::vector<Zombie>& zombies() const { return z_; }
    PeopleNav& nav() { return nav_; }

private:
    struct Group {
        Mesh mesh{};
        Texture2D tex{};
        int nv = 0;
        std::vector<float> pos, nor, sw, outP, outN;
        std::vector<uint8_t> si;
        std::vector<unsigned char> outC;
    };
    struct Model {
        int nb = 0;
        std::vector<int> par, keyId, byKey;
        std::vector<V3> restT;
        std::vector<Q4> restQ;
        std::vector<M4> inv;
        std::vector<Group> groups;
        int headBone = -1;
        BIK::ZBones zb;  // ossos usados pela reação a tiro
    };
    struct Track {
        int key;
        bool hasPos;
        std::vector<Q4> q;
        std::vector<V3> p;
    };
    struct Clip {
        std::string name;
        float dur = 0;
        std::vector<Track> tracks;
        bool ok = false;
    };

    int KeyId(const std::string& n);
    bool LoadModel(const std::string& id);
    int ClipIndex(const std::string& name);  // carrega sob demanda; -1 se não existir
    Texture2D Tex(const std::string& name);
    void EvalAct(const ZAct& a, const Model& m, std::vector<V3>& T, std::vector<Q4>& Q) const;
    void Play(Zombie& z, const ZPick& p);
    ZPick Pick(Zombie& z, int st, const ZType& T);
    void Advance(Zombie& z, float dt);
    void Pose(Zombie& z, float time, std::vector<M4>& J, M4& base);

    // IA
    void StartWave();
    void SpawnZ();
    void ZNoise(float x, float z, float r);
    void ZAlert(Zombie& q);
    void ZDamage(Zombie& z, float dmg, bool head);
    void ZBoom(Zombie& z);
    void ZHurt(float dm, float kx, float kz) {
        if (curTid_ == 0) { if (!tdead_ && onHurt) onHurt(dm, kx, kz); }
        else if (onHurtRemote) onHurtRemote(curTid_, dm, kx, kz);
    }
    void Bile(int id, float t) { if (id == 0) bileT_ = std::max(bileT_, t); else if (onBileRemote) onBileRemote(id, t); }
    bool Los3(float ax, float az, float bx, float bz, float ya, float yb) const;
    bool ZWall(float ax, float az, float bx, float bz) const;
    XZ NavWp(Zombie& e, float tx, float tz, float dt);
    void AddFeed(const std::string& s);
    void Tick(float dt, const CarSystem* cars);

    // vômito / partículas
    void VomEmit(Zombie& z, float dt);
    void VomStep(float dt);

    float R01() { rng_ = rng_ * 1664525u + 1013904223u; return float(rng_ >> 8) / 16777216.0f; }

    const MapSF* map_ = nullptr;
    PeopleNav nav_;
    std::string root_;
    std::map<std::string, Model> models_;
    std::vector<Clip> clips_;
    std::unordered_map<std::string, int> clipIdx_;
    std::unordered_map<std::string, int> keys_;
    std::map<std::string, Texture2D> texs_;
    std::vector<ZType> types_;
    std::vector<Zombie> z_;
    Material mat_{};
    int nextId_ = 1;
    float toSpawn_ = 0, wvT_ = 5, spT_ = 0;
    int tanks_ = 0;
    bool horde_ = false, clr_ = false;
    float tx_ = 0, tz_ = 0;
    std::vector<Target> tg_;
    int curTid_ = 0, curShooter_ = 0;
    float shx_ = 0, shz_ = 0;
    float hitY_ = -1, hitLat_ = 0;  // altura/lado do último tiro (reação a tiro); -1 = desconhecido
    bool client_ = false;
    bool tdead_ = false;
    float bileT_ = 0;
    int pathBudget_ = 2;
    uint32_t rng_ = 987654321u;
    unsigned frame_ = 0;

    struct VomP { V3 p, v; float l, L, sz; int kind; };
    struct VomS { V3 p; float l, L, s; };
    std::vector<VomP> vomP_;
    std::vector<VomS> vomS_;
    struct Puff { V3 p, v; float l, L; unsigned col; };
    std::vector<Puff> puffs_;
    bool loaded_ = false;
};
