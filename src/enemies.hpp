// Soldados / polícia a pé e viaturas (porte de updEnemy, shootE, eFire, squadTick, findCover, polDispatch do JS).
// Modo "soldados": 18 inimigos pela cidade; a cada 3 mortes uma viatura sai da delegacia e despeja 2 policiais.
#pragma once
#include <functional>
#include <string>
#include <vector>

#include "character.hpp"
#include "euphoria.hpp"
#include "map_sf.hpp"
#include "math3d.hpp"
#include "peoplenav.hpp"
#include "vehicle.hpp"
#include "weapons.hpp"

struct PlayerView {
    float x = 0, y = 0, z = 0, eyeY = 1.6f, speed = 0;
    bool crouch = false, dead = false;
};

class EnemySystem {
public:
    enum Mode { kNone, kDecide, kStand, kStrafe, kCharge, kFlank, kSearch, kToCover, kHide, kBlind, kPeek };
    struct Cover { float x = 0, z = 0; int box = -1; };
    struct Enemy {
        int id = 0;
        int type = 1;  // 0 patrulha, 1 policial, 2 militar, 3 swat, 4 pesado
        float x = 0, z = 0, yaw = 0;
        float hp = 5, hp0 = 5, spd = 1, acc = 1, cdm = 1, dmg = 1;
        bool dead = false, chase = false, sn = false;
        float t = 0, lt = 0, rt = 0, aim = 0, cool = 1, rl = 0, stg = 0, duck = 0, lost = 0, mt = 0, dcd = 0;
        int ammo = 12, bs = 1;
        bool bEnd = false, reCover = false, healed = false;
        float lx = 0, lz = 0, side = 1, sdT = 0, wait = 0, look = 0, pt = 0, tx = 0, tz = 0, hideT = 0;
        int bf = 0, pk = 0, peeks = 0;
        float rtr = 0;
        char role = 0;  // 0 nada, 'a' ataque, 'c' cobertura, 'f' flanco
        float tk = 0, tkc = 0;
        Mode mode = kNone;
        bool hasCv = false, hasFw = false;
        Cover cv;
        int relocBox = -1;
        float fwx = 0, fwz = 0;
        // navegação
        std::vector<XZ> np;
        int ni = 1, nbk = 0;
        float ngx = 0, ngz = 0, nrt = 0, nct = 0, nlt = 0, nst = 0, nsx = 0, nsz = 0, nwg = 0, nwx = 0, nwz = 0;
        bool nlos = false, nHasS = false;
        // animação
        float sm = 0, px = 0, pz = 0, crw = 0, cb = 0, dw = 0, tIdle = 0, tWalk = 0, tRun = 0, tCrI = 0, tCrW = 0;
        float flash = 0;
        float fireT = 0, kick = 0, ak = 0, tw = 0;  // tempo desde o último tiro, coice, mira suavizada, torção do tronco
        // Euphoria: ragdoll ativo (só nos policiais)
        euph::Rag rag;
        float gyPrev = -1e9f, carCd = 0;
    };

    bool Load(const std::string& playerDir, const MapSF& map, PeopleNav* nav, const WeaponSystem* weapons);
    void Unload();
    void Reset();
    void SetActive(bool on) { active_ = on; }
    bool active() const { return active_; }
    void SetPlayer(const PlayerView& p) { pv_ = p; }
    void Update(float dt, CarSystem* cars);
    void Draw(float time);

    bool BulletHit(const V3& p, const V3& dir, float dmg);
    void MeleeHit(float px, float pz, float yaw, float rng, float dmg);
    void Hear(float x, float z, float yaw);  // tiros do jogador (enemyHear)
    void Dispatch(CarSystem& cars);          // polDispatch: a viatura mais antiga sai da delegacia
    // Explosão: derruba e arremessa os policiais num raio (reação Euphoria: mãos protegendo a cabeça). Nenhum item do jogo chama ainda.
    void Blast(float x, float y, float z, float radius, float power);

    int kills = 0, cash = 0;
    std::function<void(float dmg, bool head, float dx, float dz)> onHurt;
    std::function<void()> onKill;
    std::function<void(const std::string&)> onToast;
    std::function<void(float vol)> onShot;  // som de tiro inimigo (volume por distância)
    const std::vector<Enemy>& enemies() const { return e_; }
    struct PCar { int car = -1; int state = 0; float t = 0, stuck = 0, sx = 0, sz = 0, rt = 0, rev = 0; bool crew = false; std::vector<XZ> path; int pi = 0; };  // 0 parada, 1 indo, 2 chegou
    const std::vector<PCar>& pcars() const { return pc_; }

private:
    struct Bullet { V3 p, v; float l, l0, dm; int ownCar; };
    static constexpr int kTarget = 18, kPolKills = 3;

    void ApplyType(Enemy& e);
    void MkEnemy(float x, float z);
    void SpawnOne(float minD);
    void UpdEnemy(Enemy& e, float dt);
    void SquadTick(float dt);
    void StepBullets(float dt, CarSystem* cars);
    void HitEnemy(Enemy& e, float dmg, const V3* hitPos = nullptr, const V3* hitDir = nullptr, euph::Cause cause = euph::Cause::Shot, float speed = 0);
    // ---- Euphoria ----
    void ReactEuph(Enemy& e, float dmg, const V3* hitPos, const V3* hitDir, euph::Cause cause, float speed, bool lethal);
    void StartRag(Enemy& e);
    void UpdRag(Enemy& e, float dt);
    void CheckCars(Enemy& e);
    void ApplyRagPose(const euph::Rag& r, const V3& pos, float yaw, float frac, float lift = 0.f);
    CarSystem* cars_ = nullptr;
    int bUpLegL_ = -1, bLegL_ = -1, bFootL_ = -1, bToeL_ = -1, bUpLegR_ = -1, bLegR_ = -1, bFootR_ = -1, bToeR_ = -1, bHeadTop_ = -1;
    void CallOut(Enemy& e);
    void StartRl(Enemy& e);
    bool EFire(Enemy& e, bool run = false, bool hasT = false, float tx = 0, float ty = 0, float tz = 0, float sm = 1);
    void ShootE(Enemy& e, bool run, bool hasT, float tx, float ty, float tz, float sm);
    bool FindCover(Enemy& e, float px, float pz, int mode, Cover& out);
    bool FlankPoint(const Enemy& e, XZ& out);
    XZ NavWp(Enemy& e, float tx, float tz, float dt);
    void NewTarget(Enemy& e);
    bool Los3(float ax, float az, float bx, float bz, float ya, float yb) const;
    void SetMode(Enemy& e, Mode m) { e.mode = m; e.mt = 0; }
    void UpdPCars(float dt, CarSystem& cars);
    void SpawnCrew(PCar& pc, CarSystem& cars);
    bool RoadPath(float x0, float z0, float x1, float z1, std::vector<XZ>& out);  // A* sobre as ruas (grade de 4 m)
    float R01() { rng_ = rng_ * 1664525u + 1013904223u; return float(rng_ >> 8) / 16777216.0f; }
    int RInt(int n) { return (int)(R01() * n) % n; }

    const MapSF* map_ = nullptr;
    PeopleNav* nav_ = nullptr;
    const WeaponSystem* wp_ = nullptr;
    Character ch_;
    int cIdle_ = -1, cWalk_ = -1, cRun_ = -1, cCrI_ = -1, cCrW_ = -1, cDie_ = -1, hand_ = -1;
    int lHand_ = -1, sp0_ = -1, sp1_ = -1, sp2_ = -1, head_ = -1, rArm_ = -1, rFore_ = -1, lArm_ = -1, lFore_ = -1;
    void AimPose(Enemy& e, const V3& pos, float dt, float& gunYaw, float& gunPitch);  // tronco + braços na arma (porte compacto de Player::ApplyHold)
    std::vector<float> weights_, times_;
    std::vector<Enemy> e_;
    std::vector<Bullet> b_;
    std::vector<float> spawnQ_;
    std::vector<PCar> pc_;
    PlayerView pv_;
    bool active_ = false, loaded_ = false;
    int nextId_ = 1, pathBudget_ = 2;
    float sqT_ = 0, sqS_ = 0, pSpd_ = 0, pPx_ = 0, pPz_ = 0;
    int lastDispatchKills_ = 0;
    std::vector<uint8_t> roadOk_;  // célula de rua com folga para um carro
    std::vector<float> rg_;
    std::vector<int> rp_, rv_, rc_;
    int rstamp_ = 0;
    uint32_t rng_ = 24681357u;
    int gunPist_ = -1, gunSmg_ = -1, gunAk_ = -1, gunLmg_ = -1;
};
