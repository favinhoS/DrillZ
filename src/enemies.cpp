#include "enemies.hpp"

#include <algorithm>
#include <cmath>
#include <queue>

namespace {
struct WT { int mag; int bn0, bn1; float iv, ps0, ps1, rl, rng, pf0, pf1, sp; };
const WT kWT[5] = {
    {12, 1, 2, .6f, 1.1f, 2.f, 2.2f, 24, 11, 17, .045f},   // patrulha
    {12, 1, 3, .42f, 1.f, 1.9f, 2.2f, 26, 9, 15, .04f},    // policial
    {30, 3, 5, .15f, 1.1f, 2.f, 2.6f, 30, 8, 14, .05f},    // militar
    {24, 2, 4, .18f, 1.1f, 2.f, 2.5f, 28, 8, 14, .06f},    // swat
    {24, 2, 4, .22f, 1.f, 1.8f, 2.8f, 28, 5, 10, .055f},   // pesado
};
const float kTint[5][3] = {{.62f, .71f, .85f}, {1, 1, 1}, {.29f, .36f, .16f}, {.23f, .26f, .32f}, {.11f, .13f, .19f}};
constexpr float kVR = 30.0f, kHalf = 1.1f;
float Sm(float a, float b, float x) { float t = std::max(0.f, std::min(1.f, (x - a) / (b - a))); return t * t * (3 - 2 * t); }
float Wrap(float t, float d) { if (d <= 0) return 0; t = std::fmod(t, d); return t < 0 ? t + d : t; }
}  // namespace

bool EnemySystem::Load(const std::string& playerDir, const MapSF& map, PeopleNav* nav, const WeaponSystem* weapons) {
    map_ = &map; nav_ = nav; wp_ = weapons;
    {   // modelo do policial (GTA cop, já pesado para o esqueleto do CJ por tools/convert_cop.py); sem ele, usa o CJ
        std::string copDir = playerDir;
        size_t sl = copDir.find_last_of("/\\");
        copDir = (sl == std::string::npos ? std::string() : copDir.substr(0, sl + 1)) + "cop";
        if (!ch_.Load(playerDir, copDir)) {
            TraceLog(LOG_WARNING, "Enemies: assets/cop nao encontrado, usando o modelo do CJ");
            if (!ch_.Load(playerDir)) return false;
        }
    }
    cIdle_ = ch_.ClipIndex("Idle"); cWalk_ = ch_.ClipIndex("Walking"); cRun_ = ch_.ClipIndex("Running");
    cCrI_ = ch_.ClipIndex("Crouch_Idle"); cCrW_ = ch_.ClipIndex("Crouched_W"); cDie_ = ch_.ClipIndex("Die");
    hand_ = ch_.NodeByName("RightHand"); lHand_ = ch_.NodeByName("LeftHand");
    sp0_ = ch_.NodeByName("Spine"); sp1_ = ch_.NodeByName("Spine1"); sp2_ = ch_.NodeByName("Spine2"); head_ = ch_.NodeByName("Head");
    rArm_ = ch_.NodeByName("RightArm"); rFore_ = ch_.NodeByName("RightForeArm");
    lArm_ = ch_.NodeByName("LeftArm"); lFore_ = ch_.NodeByName("LeftForeArm");
    if (cIdle_ < 0 || cWalk_ < 0 || cRun_ < 0 || cCrI_ < 0 || cCrW_ < 0 || cDie_ < 0) return false;
    weights_.assign(ch_.ClipCount(), 0.f);
    times_.assign(ch_.ClipCount(), 0.f);
    {   // Euphoria: mede a pose parada do esqueleto (comprimentos reais dos ossos) para calibrar o ragdoll
        bUpLegL_ = ch_.NodeByName("LeftUpLeg"); bLegL_ = ch_.NodeByName("LeftLeg"); bFootL_ = ch_.NodeByName("LeftFoot"); bToeL_ = ch_.NodeByName("LeftToeBase");
        bUpLegR_ = ch_.NodeByName("RightUpLeg"); bLegR_ = ch_.NodeByName("RightLeg"); bFootR_ = ch_.NodeByName("RightFoot"); bToeR_ = ch_.NodeByName("RightToeBase");
        bHeadTop_ = ch_.NodeByName("HeadTop_End");
        std::vector<float> w(ch_.ClipCount(), 0.f), t(ch_.ClipCount(), 0.f);
        w[cIdle_] = 1.f;
        ch_.SetPose(w, t, 0.f, 0.f);
        const char* names[euph::NP] = {"Hips", "Spine1", "Spine2", "Head", "LeftArm", "RightArm", "LeftForeArm", "RightForeArm", "LeftHand", "RightHand",
                                       "LeftUpLeg", "RightUpLeg", "LeftLeg", "RightLeg", "LeftFoot", "RightFoot"};
        V3 W[euph::NP]; bool ok = true;
        for (int i = 0; i < euph::NP; i++) {
            int n = ch_.NodeByName(names[i]);
            if (n < 0) { ok = false; break; }
            W[i] = ch_.NodeWorldPos(n, V3{0, 0, 0}, 0.f, 1.f);
        }
        if (ok) euph::Calibrate(W, W[euph::L_FOOT].y);
        else TraceLog(LOG_WARNING, "Euphoria: esqueleto sem algum osso necessario, ragdoll desligado");
    }
    gunPist_ = weapons->IndexOf("pist"); gunSmg_ = weapons->IndexOf("smg"); gunAk_ = weapons->IndexOf("ak"); gunLmg_ = weapons->IndexOf("lmg");
    loaded_ = true;
    return true;
}

void EnemySystem::Unload() { if (loaded_) ch_.Unload(); loaded_ = false; }

void EnemySystem::Reset() {
    e_.clear(); b_.clear(); spawnQ_.clear();
    pc_.clear();
    kills = 0; cash = 0; sqT_ = 0;
}

void EnemySystem::ApplyType(Enemy& e) {
    float r = R01(), th = std::min(kills * .025f, .4f);
    auto set = [&](int t, float hp, float spd, float acc, float cdm, float dmg) { e.type = t; e.hp = hp; e.spd = spd; e.acc = acc; e.cdm = cdm; e.dmg = dmg; };
    if (r < .22f) set(0, 3, 1, 1.6f, .7f, .6f);
    else if (r < .7f - th) set(1, 5, 1, 1.2f, .8f, .7f);
    else if (r < .82f - th * .6f) set(2, 8, 1.05f, 1.05f, .9f, .9f);
    else if (r < .93f - th * .5f) set(3, 11, 1.1f, 1, 1, 1);
    else set(4, 18, 1, .9f, 1, 1.3f);
    e.hp0 = e.hp;
}

void EnemySystem::MkEnemy(float x, float z) {
    Enemy e;
    e.id = nextId_++;
    e.x = e.px = x; e.z = e.pz = z;
    e.yaw = R01() * 6.28f;
    ApplyType(e);
    e.ammo = kWT[e.type].mag;
    e.cool = 1 + R01();
    e_.push_back(std::move(e));
    NewTarget(e_.back());
}

void EnemySystem::NewTarget(Enemy& e) {
    for (int t = 0; t < 8; t++) {
        e.tx = e.x + (R01() - .5f) * 40; e.tz = e.z + (R01() - .5f) * 40;
        if (map_->IsFree(e.tx, e.tz, 1.2f)) break;
    }
    e.pt = 0;
}

void EnemySystem::SpawnOne(float minD) {
    float x = 0, z = 0;
    bool ok = false;
    for (int i = 0; i < 60 && !ok; i++) {
        x = MapSF::X0 + R01() * (MapSF::X1 - MapSF::X0); z = MapSF::Z0 + R01() * (MapSF::Z1 - MapSF::Z0);
        ok = std::hypot(x - pv_.x, z - pv_.z) > minD && map_->IsFree(x, z, 1.5f);
    }
    if (ok) MkEnemy(x, z);
}

bool EnemySystem::Los3(float ax, float az, float bx, float bz, float ya, float yb) const {
    float dx = bx - ax, dz = bz - az, d = std::sqrt(dx * dx + dz * dz);
    int n = (int)std::ceil(d / .25f);
    for (int s = 1; s < n; s++) {
        float u = (float)s / n;
        if (map_->PointInBox(ax + dx * u, ya + (yb - ya) * u, az + dz * u)) return false;
    }
    return true;
}

XZ EnemySystem::NavWp(Enemy& e, float tx, float tz, float dt) {
    const float ex = e.x, ez = e.z, d = std::hypot(tx - ex, tz - ez);
    if (d < 1.3f) { e.np.clear(); return {tx, tz}; }
    if (e.nwg > 0) { e.nwg -= dt; return {ex + e.nwx * 3, ez + e.nwz * 3}; }
    e.nlt -= dt; e.nrt -= dt; e.nct -= dt;
    if (e.nlt <= 0) { e.nlt = .1f + R01() * .08f; e.nlos = d < 50 && nav_->Los(ex, ez, tx, tz); }
    e.nst += dt;
    if (e.nst > .9f) {
        float mvd = std::hypot(ex - (e.nHasS ? e.nsx : ex), ez - (e.nHasS ? e.nsz : ez));
        e.nsx = ex; e.nsz = ez; e.nst = 0; e.nHasS = true;
        if (mvd < .35f) {
            e.nrt = 0; e.nct = 0; e.nlos = false; e.nlt = .6f; e.nbk++;
            if (!e.np.empty() && e.ni < (int)e.np.size() - 1) e.ni++;
            if (e.nbk >= 2) { e.nbk = 0; float a = R01() * 6.283f; e.nwx = std::sin(a); e.nwz = std::cos(a); e.nwg = .5f; }
        } else e.nbk = 0;
    }
    if (e.nlos) { e.np.clear(); return {tx, tz}; }
    bool far = e.np.empty() || std::hypot(tx - e.ngx, tz - e.ngz) > std::max(2.5f, d * .12f);
    if (e.np.empty() || e.nrt <= 0 || (far && e.nct <= 0)) {
        if (pathBudget_ > 0) {
            pathBudget_--;
            if (!nav_->Path(ex, ez, tx, tz, e.np)) e.np.clear();
            e.ni = 1; e.ngx = tx; e.ngz = tz; e.nrt = .9f + R01() * .7f; e.nct = .35f;
        }
    }
    if (e.np.size() < 2) return {tx, tz};
    int i = std::max(1, e.ni);
    while (i < (int)e.np.size() - 1 && std::hypot(e.np[i].x - ex, e.np[i].z - ez) < .9f) i++;
    e.ni = i;
    int bi = i;
    for (int q = std::min((int)e.np.size() - 1, i + 3); q > i; q--)
        if (std::hypot(e.np[q].x - ex, e.np[q].z - ez) < 14 && nav_->Los(ex, ez, e.np[q].x, e.np[q].z)) { bi = q; break; }
    return e.np[bi];
}

// ---------------------------------------------------------------- tiro ----------------------------------------------------------------
void EnemySystem::StartRl(Enemy& e) {
    if (e.rl > 0) return;
    e.rl = kWT[e.type].rl * (.9f + R01() * .3f);
}

void EnemySystem::ShootE(Enemy& e, bool run, bool hasT, float tx, float ty, float tz, float sm) {
    const WT& W = kWT[e.type];
    float fx = -std::sin(e.yaw), fz = -std::cos(e.yaw);
    float gy = map_->HeightAt(e.x, e.z);
    float ox = e.x + fx * .75f, oy = gy + (e.crw > .5f ? .9f : 1.32f), oz = e.z + fz * .75f;
    float dx = (hasT ? tx : pv_.x) - ox, dy = (hasT ? ty : pv_.y + (pv_.crouch ? 0.8f : 1.2f)) - oy, dz = (hasT ? tz : pv_.z) - oz;
    float d = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (d < 1e-4f) d = 1;
    float sp = W.sp * e.acc * (run ? 1.8f : 1.f) * (1 + std::min(d, 32.f) / 18.f) * (1 + std::min(pv_.speed, 9.5f) * .07f) *
               (1 + std::max(0.f, 1 - e.aim / 2.4f) * 2.2f) * (e.stg > 0 ? 2.f : 1.f) * sm;
    V3 v{dx / d + (R01() - .5f) * sp, dy / d + (R01() - .5f) * sp * .6f, dz / d + (R01() - .5f) * sp};
    float l = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    v = {v.x / l * 20, v.y / l * 20, v.z / l * 20};
    b_.push_back({{ox, oy, oz}, v, 2.5f, 2.5f, 6 * e.dmg, -1});
    e.fireT = .6f; e.kick = 1.f;
    if (d < 45 && onShot) onShot(std::max(.05f, .55f - d / 80));
}

bool EnemySystem::EFire(Enemy& e, bool run, bool hasT, float tx, float ty, float tz, float sm) {
    const WT& W = kWT[e.type];
    if (e.rl > 0 || e.ammo <= 0 || e.stg > 0 || e.rt > 0) return false;
    ShootE(e, run, hasT, tx, ty, tz, sm);
    e.ammo--;
    if (--e.bs > 0) e.cool = W.iv;
    else {
        e.bs = W.bn0 + RInt(W.bn1 - W.bn0 + 1);
        e.cool = W.iv + W.ps0 + R01() * (W.ps1 - W.ps0);
        e.bEnd = true;
    }
    if (e.ammo <= 0) { StartRl(e); e.cool = std::max(e.cool, .4f); }
    return true;
}

void EnemySystem::CallOut(Enemy& e) {
    for (auto& o : e_) {
        if (&o == &e || o.dead || o.chase) continue;
        if (std::hypot(o.x - e.x, o.z - e.z) < 30) {
            o.chase = true; o.lost = 3; o.mode = kNone; o.lx = e.lx + (R01() - .5f) * 6; o.lz = e.lz + (R01() - .5f) * 6;
            o.rt = .3f + R01() * .6f; o.aim = 0; o.cool = std::max(o.cool, .8f + R01() * .6f);
        }
    }
}

void EnemySystem::Hear(float x, float z, float yaw) {
    float fx = -std::sin(yaw), fz = -std::cos(yaw);
    for (auto& o : e_) {
        if (o.dead) continue;
        float dx = o.x - x, dz = o.z - z, d = std::max(.001f, std::hypot(dx, dz));
        if (d > 46) continue;
        if (!o.chase) {
            if (R01() < .75f) { o.chase = true; o.lost = 2; o.mode = kNone; o.lx = x + (R01() - .5f) * 10; o.lz = z + (R01() - .5f) * 10; o.rt = .35f + R01() * .6f; o.aim = 0; o.cool = std::max(o.cool, .8f); }
        } else if (!o.sn) { o.lx = x + (R01() - .5f) * 7; o.lz = z + (R01() - .5f) * 7; o.lost = std::min(o.lost, 3.f); }
        if (d < 36 && (dx * fx + dz * fz) / d > .97f && o.sn && o.duck <= 0 && R01() < .55f) o.duck = .5f + R01() * .7f;
    }
}

// ---------------------------------------------------------------- cobertura ----------------------------------------------------------------
bool EnemySystem::FindCover(Enemy& e, float px, float pz, int mode, Cover& out) {
    float bs = 1e9f;
    bool found = false;
    int skip = e.relocBox;
    e.relocBox = -1;
    float de = std::hypot(e.x - px, e.z - pz);
    for (int i : nav_->walkIdx()) {
        const auto& k = map_->boxes[i];
        if (i == skip || std::hypot(k[0] - e.x, k[1] - e.z) > 26 || std::hypot(k[0] - px, k[1] - pz) < 2) continue;
        float ux = k[0] - px, uz = k[1] - pz, ul = std::max(.001f, std::hypot(ux, uz));
        ux /= ul; uz /= ul;
        float tx = std::fabs(ux) > 1e-4f ? k[2] / std::fabs(ux) : 1e9f, tz = std::fabs(uz) > 1e-4f ? k[3] / std::fabs(uz) : 1e9f;
        float t = std::min(tx, tz) + .8f;
        float cx = k[0] + ux * t, cz = k[1] + uz * t, dp = std::hypot(cx - px, cz - pz);
        bool bad = !map_->Inside(cx, cz) || dp < 5 || nav_->Blocked(cx, cz);
        if (mode == 1 && (dp < 7 || dp > de - 3)) bad = true;
        if (mode == 2 && dp < 12) bad = true;
        if (bad) continue;
        for (auto& o : e_) if (&o != &e && !o.dead && o.hasCv && std::hypot(o.cv.x - cx, o.cv.z - cz) < 1.6f) { bad = true; break; }
        if (bad) continue;
        if (Los3(cx, cz, px, pz, map_->HeightAt(cx, cz) + .85f, map_->HeightAt(px, pz) + 1.6f)) continue;  // precisa esconder
        float sc = mode == 1 ? dp + std::hypot(cx - e.x, cz - e.z) * .3f + R01() * 2
                 : mode == 2 ? std::hypot(cx - e.x, cz - e.z) - dp * .6f + R01() * 2
                             : std::hypot(cx - e.x, cz - e.z) + (std::min(k[2], k[3]) < 1.3f ? 2.5f : 0.f) + R01() * 3;
        if (sc < bs) { bs = sc; out = {cx, cz, i}; found = true; }
    }
    return found;
}

bool EnemySystem::FlankPoint(const Enemy& e, XZ& out) {
    float base = std::atan2(e.x - pv_.x, e.z - pv_.z), sd = R01() < .5f ? -1.f : 1.f;
    for (int t = 0; t < 8; t++) {
        float an = base + sd * (1.15f + R01() * .5f) * (t % 2 ? -1.f : 1.f), r = 12 + R01() * 4;
        float x = pv_.x + std::sin(an) * r, z = pv_.z + std::cos(an) * r;
        if (map_->IsFree(x, z, 1.2f)) { out = {x, z}; return true; }
    }
    return false;
}

void EnemySystem::SquadTick(float dt) {
    sqT_ -= dt;
    if (sqT_ > 0) return;
    const float h = .8f;
    sqT_ = h;
    std::vector<Enemy*> act;
    for (auto& e : e_) { if (!e.dead && e.chase) act.push_back(&e); else e.role = 0; }
    if (act.empty()) { sqS_ = 0; return; }
    sqS_ = pSpd_ < 1.8f ? sqS_ + h : 0;
    std::sort(act.begin(), act.end(), [&](Enemy* p, Enemy* q) {
        return (p->sn ? 0 : 100) + std::hypot(p->x - pv_.x, p->z - pv_.z) < (q->sn ? 0 : 100) + std::hypot(q->x - pv_.x, q->z - pv_.z);
    });
    int maxA = 2 + (act.size() > 6 ? 1 : 0), nA = 0;
    bool hasF = false;
    for (auto* e : act) {
        if (e->tkc > 0) e->tkc -= h;
        if (e->role == 'a') { e->tk -= h; if (e->type != 4 && e->tk <= 0 && (int)act.size() > maxA) { e->role = 0; e->tkc = 3 + R01() * 2; } else nA++; }
        if (e->role == 'f') hasF = true;
    }
    for (auto* e : act) {
        if (e->role == 'a' || e->role == 'f') continue;
        if (e->type == 4 || (nA < maxA && !(e->tkc > 0))) { e->role = 'a'; e->tk = 4 + R01() * 3; nA++; }
        else e->role = 'c';
    }
    if (!hasF && act.size() >= 3 && sqS_ > 2.5f && R01() < .5f) {
        Enemy* pick = nullptr;
        for (int i = (int)act.size() - 1; i >= 0; i--) {
            Enemy* e = act[i];
            if (e->type == 4 || e->hp < e->hp0 * .5f || e->rl > 0) continue;
            if (!pick || (e->type == 3 && pick->type != 3)) pick = e;
        }
        if (pick && std::hypot(pick->x - pv_.x, pick->z - pv_.z) > 12) { pick->role = 'f'; SetMode(*pick, kDecide); }
    }
}

// ---------------------------------------------------------------- IA de um inimigo ----------------------------------------------------------------
void EnemySystem::UpdEnemy(Enemy& e, float dt) {
    if (e.flash > 0) e.flash -= dt;
    if (e.fireT > 0) e.fireT -= dt;
    e.kick = std::max(0.f, e.kick - dt * 7.f);
    if (e.carCd > 0) e.carCd -= dt;
    if (e.rag.on) {  // Euphoria: o ragdoll assume o corpo (cambaleia, cai, levanta); a IA fica parada enquanto isso
        UpdRag(e, dt);
        if (e.dead) e.t += dt;
        if (e.dead || e.rag.on) { e.sm = 0; return; }
    }
    if (e.dead) { e.t += dt; return; }
    if (cars_) CheckCars(e);
    if (e.rag.on) { e.sm = 0; return; }
    const WT& W = kWT[e.type];
    e.cool -= dt * e.cdm;
    const float ox0 = e.x, oz0 = e.z;
    if (e.rl > 0) { e.rl -= dt; if (e.rl <= 0) { e.rl = 0; e.ammo = W.mag; e.bs = 1; } }
    if (e.stg > 0) e.stg -= dt;
    if (e.duck > 0) e.duck -= dt;
    if (e.rt > 0) e.rt -= dt;
    const bool pDead = pv_.dead;
    float dx = pv_.x - e.x, dz = pv_.z - e.z, d = std::max(.001f, std::hypot(dx, dz));
    float fx = -std::sin(e.yaw), fz = -std::cos(e.yaw);
    e.lt -= dt;
    if (e.lt <= 0) {
        e.lt = .07f + R01() * .05f;
        float vr = kVR * (pv_.crouch ? .75f : 1.f);
        bool near = d < 4;
        e.sn = !pDead && d < vr && ((dx * fx + dz * fz) / d > std::cos(kHalf) || near) &&
               Los3(e.x, e.z, pv_.x, pv_.z, map_->HeightAt(e.x, e.z) + (e.crw > .5f ? .9f : 1.55f), pv_.eyeY - .1f);
    }
    bool seen = e.sn && !pDead;
    if (seen) {
        if (!e.chase) { e.chase = true; e.mode = kNone; e.rt = .7f + R01() * .8f; e.aim = 0; e.cool = std::max(e.cool, 1.f); e.lx = pv_.x; e.lz = pv_.z; CallOut(e); }
        e.lost = 0; e.lx = pv_.x; e.lz = pv_.z;
        if (e.rt <= 0) e.aim += dt;
    } else {
        e.aim = std::max(0.f, e.aim - dt * .5f);
        if (e.chase) {
            Mode m0 = e.mode;
            e.lost += dt * ((m0 == kHide || m0 == kPeek || m0 == kToCover || m0 == kBlind) ? .35f : 1.f);
            if (pDead || e.lost > 10) { e.chase = false; e.mode = kNone; e.hasCv = false; e.wait = 0; NewTarget(e); }
        }
    }
    const bool al = e.chase;
    float want = e.yaw, rate = 3, sp = 0;
    bool hasMv = false;
    float mvx = 0, mvz = 0;
    Mode md = kNone;
    float hpf = e.hp / std::max(1.f, e.hp0);
    auto fwd = [&](float tx, float tz) { XZ q = NavWp(e, tx, tz, dt); float qx = q.x - e.x, qz = q.z - e.z, ql = std::max(.001f, std::hypot(qx, qz)); mvx = qx / ql; mvz = qz / ql; hasMv = true; };
    if (al) {
        e.mt += dt; e.dcd -= dt;
        if (e.mode == kNone) SetMode(e, kDecide);
        if (seen && e.mode == kSearch) SetMode(e, kDecide);
        if (!seen && (e.mode == kStand || e.mode == kStrafe || e.mode == kCharge) && e.lost > .7f) SetMode(e, kSearch);
        if (e.reCover) { e.reCover = false; if (e.dcd <= 0 && (e.mode == kStand || e.mode == kStrafe || e.mode == kPeek || e.mode == kCharge)) SetMode(e, kDecide); }
        if (seen && d < 4.5f && e.mode != kCharge && e.mode != kDecide && e.type != 0) SetMode(e, kCharge);
        if (e.mode == kDecide) {
            e.dcd = 1.2f;
            bool far = std::hypot(e.lx - e.x, e.lz - e.z) < 24;
            if (e.role == 'f') {
                XZ fp;
                if (FlankPoint(e, fp)) { e.fwx = fp.x; e.fwz = fp.z; e.hasFw = true; e.hasCv = false; SetMode(e, kFlank); }
                else e.role = 'a';
            }
            if (e.mode == kDecide) {
                Cover cp;
                bool got = false;
                if (hpf < .3f && far && e.type != 4 && R01() < .7f && FindCover(e, e.lx, e.lz, 2, cp)) { e.cv = cp; e.hasCv = true; e.rtr = 1; SetMode(e, kToCover); got = true; }
                if (!got) {
                    bool wantCover = (hpf < .55f || e.ammo <= W.mag * .2f || e.duck > 0 || e.role == 'c' || R01() < (e.type == 0 ? .6f : .35f)) && far && e.type != 4;
                    bool have = false;
                    if (wantCover) {
                        if (e.role == 'c' && e.type != 0 && R01() < .45f) have = FindCover(e, e.lx, e.lz, 1, cp);
                        if (!have) have = FindCover(e, e.lx, e.lz, 0, cp);
                    }
                    if (have) { e.cv = cp; e.hasCv = true; SetMode(e, kToCover); }
                    else {
                        e.hasCv = false;
                        if (d < 8 || (e.type == 4 && R01() < .6f)) SetMode(e, kCharge);
                        else { e.side = R01() < .5f ? -1.f : 1.f; e.sdT = 1 + R01() * 1.2f; SetMode(e, R01() < .55f ? kStrafe : kStand); }
                    }
                }
            }
        }
        md = e.mode;
        float face = std::atan2(-dx, -dz);
        if (e.rt > 0) { want = std::atan2(-(e.lx - e.x), -(e.lz - e.z)); rate = 8; }
        else if (md == kStand || md == kStrafe) {
            if (seen) {
                want = face; rate = 9;
                if (md == kStrafe) {
                    e.sdT -= dt; if (e.sdT <= 0) { e.side = -e.side; e.sdT = 1 + R01() * 1.4f; }
                    mvx = -dz / d * e.side; mvz = dx / d * e.side; hasMv = true; sp = 2.6f;
                    if (d > W.pf1 + 3) { fwd(pv_.x, pv_.z); sp = 3.6f; } else if (d < W.pf0 - 2) { mvx = -dx / d; mvz = -dz / d; sp = 2.6f; }
                } else {
                    if (d > W.pf1) { fwd(pv_.x, pv_.z); sp = 3.6f; }
                    else if (d < W.pf0 - 1) { mvx = -dx / d; mvz = -dz / d; hasMv = true; sp = 2.6f; }
                }
                if (e.rl > 0) { mvx = -dz / d * e.side; mvz = dx / d * e.side; hasMv = true; sp = 3; }
                if (d < W.rng && e.cool <= 0 && std::fabs(AngDiff(e.yaw, face)) < .2f) EFire(e, sp > 3);
            }
            if (e.dcd <= 0 && e.mt > (md == kStrafe ? 3.5f : 4.5f)) SetMode(e, kDecide);
            if (e.role == 'c' && e.dcd <= 0 && e.mt > 1.3f && e.type != 4) SetMode(e, kDecide);
        } else if (md == kCharge) {
            if (seen) {
                want = face; rate = 9;
                if (d > 4) { fwd(pv_.x, pv_.z); sp = 5; } else if (d < 2.2f) { mvx = -dx / d; mvz = -dz / d; hasMv = true; sp = 2.5f; }
                if (d < 20 && e.cool <= 0 && std::fabs(AngDiff(e.yaw, face)) < .25f) EFire(e, true);
            } else SetMode(e, kSearch);
            if (e.mt > 6) SetMode(e, kDecide);
        } else if (md == kFlank) {
            float fwx = e.hasFw ? e.fwx : e.lx, fwz = e.hasFw ? e.fwz : e.lz, fd = std::hypot(fwx - e.x, fwz - e.z);
            if (seen && d < 20) { e.role = 'a'; e.tk = 5; SetMode(e, kStrafe); e.side = R01() < .5f ? -1.f : 1.f; e.sdT = 1.2f; }
            else if (fd > 2.5f) { fwd(fwx, fwz); want = std::atan2(-mvx, -mvz); rate = 8; sp = 5; }
            else {
                e.hasFw = false;
                XZ np;
                if (FlankPoint(e, np) && e.mt < 8) { e.fwx = (np.x + pv_.x) / 2; e.fwz = (np.z + pv_.z) / 2; e.hasFw = true; }
                else { e.role = 0; SetMode(e, kSearch); }
            }
            if (e.mt > 11) { e.role = 0; SetMode(e, kDecide); }
        } else if (md == kSearch) {
            float ex = e.lx - e.x, ez = e.lz - e.z, ed = std::hypot(ex, ez);
            if (ed > 1.6f) { fwd(e.lx, e.lz); want = std::atan2(-mvx, -mvz); rate = 7; sp = 4.2f; }
            else { e.yaw += 1.5f * dt * e.side; want = e.yaw; }
            if (e.mt > 7) SetMode(e, kDecide);
        } else if (md == kToCover) {
            XZ tg = NavWp(e, e.cv.x, e.cv.z, dt);
            float tdx = tg.x - e.x, tdz = tg.z - e.z, tl = std::max(.001f, std::hypot(tdx, tdz));
            want = std::atan2(-tdx, -tdz); rate = 9; sp = 5.4f;
            if (seen) { want = face; rate = 10; mvx = tdx / tl; mvz = tdz / tl; hasMv = true; if (e.cool <= 0 && std::fabs(AngDiff(e.yaw, face)) < .3f) EFire(e, true); }
            if (std::hypot(e.cv.x - e.x, e.cv.z - e.z) < .7f) {
                SetMode(e, kHide); e.hideT = 2.5f + R01() * 2.5f; if (e.rtr > 0) e.hideT = std::max(e.hideT, 5.f);
                if (e.ammo < W.mag * .6f) StartRl(e);
                if (e.rl > 0) e.hideT = std::max(e.hideT, e.rl + .4f);
            } else if (e.mt > 8) SetMode(e, kDecide);
        } else if (md == kHide) {
            want = std::atan2(-(e.lx - e.x), -(e.lz - e.z)); rate = 5;
            if (e.ammo <= 0 && e.rl <= 0) StartRl(e);
            e.hideT -= dt;
            if (e.rtr > 0 && !e.healed && e.mt > 4 && (e.type == 1 || e.type == 0)) { e.healed = true; e.hp = std::min(e.hp0, e.hp + e.hp0 * .28f); e.rtr = 0; }
            if (seen && e.dcd <= 0 && e.mt > 4) { e.relocBox = e.cv.box; SetMode(e, kDecide); }
            else if (e.rl <= 0 && e.ammo > 0 && e.hideT > 1 && e.mt > 1 && e.cool <= 0 && e.hasCv && R01() < dt * .9f) { e.bf = 2 + RInt(3); SetMode(e, kBlind); }
            else if (e.hideT <= 0 && e.rl <= 0) { e.pk = 1 + RInt(3); e.side = R01() < .5f ? -1.f : 1.f; SetMode(e, kPeek); }
        } else if (md == kBlind) {
            want = std::atan2(-(e.lx - e.x), -(e.lz - e.z)); rate = 8;
            if (e.mt > .4f && e.cool <= 0 && e.bf > 0) {
                if (EFire(e, false, true, e.lx + (R01() - .5f) * 5, map_->HeightAt(e.lx, e.lz) + .9f + R01() * .6f, e.lz + (R01() - .5f) * 5, 2.4f)) e.bf--;
            }
            if (e.bf <= 0 || e.ammo <= 0 || e.mt > 3 || (seen && e.dcd <= 0 && e.mt > 1.5f)) { SetMode(e, kHide); e.hideT = 1 + R01() * 1.6f; }
        } else if (md == kPeek) {
            // sai de lado da cobertura para atirar e volta
            float ux = pv_.x - e.cv.x, uz = pv_.z - e.cv.z, ul = std::max(.001f, std::hypot(ux, uz));
            float ppx = e.cv.x + (-uz / ul) * e.side * 1.6f, ppz = e.cv.z + (ux / ul) * e.side * 1.6f;
            bool back = false;
            if (seen) {
                want = face; rate = 9;
                if (e.cool <= 0 && std::fabs(AngDiff(e.yaw, face)) < .2f && EFire(e) && e.bEnd) { e.bEnd = false; if (--e.pk <= 0) back = true; }
            } else {
                float qx = ppx - e.x, qz = ppz - e.z, ql = std::hypot(qx, qz);
                want = std::atan2(-(e.lx - e.x), -(e.lz - e.z)); rate = 8;
                if (ql > .4f) { sp = 3.6f; mvx = qx / ql; mvz = qz / ql; hasMv = true; } else if (e.mt > 2.8f) back = true;
            }
            if (e.mt > 5 || (e.ammo <= 0 && e.rl <= 0)) back = true;
            if (back) {
                e.peeks++;
                if (e.peeks >= 6) { e.peeks = 0; e.relocBox = e.cv.box; SetMode(e, kDecide); }
                else if (e.hasCv) SetMode(e, kToCover);
                else SetMode(e, kDecide);
            }
        }
    } else if (e.wait > 0) {
        e.wait -= dt; want = e.look; rate = 1.5f;
        if (e.wait <= 0) NewTarget(e);
    } else {
        float tx = e.tx - e.x, tz = e.tz - e.z, td = std::hypot(tx, tz);
        e.pt += dt;
        if (td < 1 || e.pt > 10) { e.wait = 1.5f + R01() * 2.5f; e.look = e.yaw + (R01() - .5f) * 3; }
        else { fwd(e.tx, e.tz); want = std::atan2(-mvx, -mvz); rate = 3; sp = 1.9f; hasMv = false; mvx = mvz = 0; hasMv = true; }
    }
    if (e.stg > 0) { sp = 0; hasMv = false; }
    e.crw = ((al && (md == kHide || md == kBlind)) || e.duck > 0) ? 1.f : 0.f;
    sp *= e.spd;
    float df = AngDiff(e.yaw, want);
    e.yaw += std::max(-rate * dt, std::min(rate * dt, df));
    if (sp > 0 && hasMv) { e.x += mvx * sp * dt; e.z += mvz * sp * dt; }
    else if (sp > 0 && std::fabs(AngDiff(e.yaw, want)) < .8f) { e.x += -std::sin(e.yaw) * sp * dt; e.z += -std::cos(e.yaw) * sp * dt; }
    nav_->PushOut(e.x, e.z, .5f);
    map_->ClampToBounds(e.x, e.z);
    float spd = std::hypot(e.x - ox0, e.z - oz0) / std::max(dt, .001f);
    e.sm += (spd - e.sm) * std::min(1.f, dt * 8);
    {   // queda: o terreno some debaixo dos pés (degrau alto / barranco) -> cai de verdade, tentando se segurar
        float gyNow = map_->HeightAt(e.x, e.z);
        if (e.gyPrev > -1e8f && euph::Calibrated()) {
            float drop = e.gyPrev - gyNow;
            if (drop > .35f && drop / std::max(dt, .001f) > 7.f) {
                float fall = drop / std::max(dt, .001f);
                e.rag.on = false;
                e.rag.Start(V3{e.x, e.gyPrev, e.z}, e.yaw, V3{-std::sin(e.yaw) * e.sm, -fall * .5f, -std::cos(e.yaw) * e.sm}, e.crw > .5f, *map_);
                ReactEuph(e, 0.f, nullptr, nullptr, euph::Cause::Fall, fall, false);
            }
        }
        e.gyPrev = gyNow;
    }
}

void EnemySystem::HitEnemy(Enemy& e, float dmg, const V3* hitPos, const V3* hitDir, euph::Cause cause, float speed) {
    if (e.dead) {  // corpo já caído: só empurra o ragdoll
        if (e.rag.on) ReactEuph(e, 0.f, hitPos, hitDir, cause, speed, false);
        return;
    }
    e.hp -= dmg; e.flash = .12f;
    if (e.hp > 0) {
        e.stg = .22f + R01() * .14f; e.cool = std::max(e.cool, .35f); e.aim = std::max(0.f, e.aim - .9f);
        if (!e.chase) e.rt = .2f;
        CallOut(e);
    }
    if (!e.chase) e.mode = kNone;
    e.chase = true; e.lost = 0; e.lx = pv_.x; e.lz = pv_.z; e.reCover = true;
    bool died = false;
    if (e.hp <= 0 && !e.dead) {
        e.dead = true; e.t = 0; died = true;
        kills++; cash += 60;
        if (onKill) onKill();
        spawnQ_.push_back(2);
    }
    ReactEuph(e, dmg, hitPos, hitDir, cause, speed, died);
}

// ---------------------------------------------------------------- Euphoria (só policiais) ----------------------------------------------------------------
void EnemySystem::StartRag(Enemy& e) {
    float gy = map_->HeightAt(e.x, e.z);
    V3 vel{-std::sin(e.yaw) * e.sm, 0, -std::cos(e.yaw) * e.sm};
    e.rag.Start(V3{e.x, gy, e.z}, e.yaw, vel, e.crw > .5f, *map_);
    e.rag.gunHeld = true;
}

void EnemySystem::ReactEuph(Enemy& e, float dmg, const V3* hitPos, const V3* hitDir, euph::Cause cause, float speed, bool lethal) {
    if (!euph::Calibrated()) return;
    using namespace euph;
    const float gy = map_->HeightAt(e.x, e.z);
    Hit h;
    h.cause = cause; h.lethal = lethal; h.speed = speed; h.armed = true;
    h.severity = std::max(0.f, std::min(1.f, dmg / std::max(.5f, e.hp0)));
    h.pos = hitPos ? *hitPos : V3{e.x, gy + (e.crw > .5f ? .8f : 1.25f), e.z};
    V3 d{0, 0, -1};
    if (hitDir) d = *hitDir; else { d = V3{e.x - pv_.x, 0, e.z - pv_.z}; }
    float dl = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
    h.dir = dl > 1e-4f ? V3{d.x / dl, d.y / dl, d.z / dl} : V3{0, 0, -1};
    // região do corpo pela altura (e pelo lado, para braços/pernas)
    h.region = Region::Chest;
    if (hitPos) {
        const float k = e.crw > .5f ? .62f : 1.f;
        float hh = (hitPos->y - gy) / k;
        float lat = (hitPos->x - e.x) * std::cos(e.yaw) - (hitPos->z - e.z) * std::sin(e.yaw);  // + = lado direito do policial
        if (hh > 1.55f) h.region = Region::Head;
        else if (hh < .85f) h.region = lat > 0 ? Region::LegR : Region::LegL;
        else if (std::fabs(lat) > .27f && hh > .8f && hh < 1.5f) h.region = lat > 0 ? Region::ArmR : Region::ArmL;
        else if (hh < 1.15f) h.region = Region::Gut;
        else h.region = Region::Chest;
    }
    if (!e.rag.on) {
        if (!lethal && cause != Cause::Car && cause != Cause::Fall && cause != Cause::Blast) {
            // nem todo tiro derruba o raciocínio do policial: quanto mais forte o tiro, mais chance de cambalear
            float ch = h.region == Region::LegL || h.region == Region::LegR ? .85f : .5f + .4f * h.severity;
            if (R01() > ch) return;
        }
        if (cause != Cause::Fall) StartRag(e);
        if (!e.rag.on) return;
    }
    if (!pv_.dead) {
        V3 ch = e.rag.p[CHEST], t{pv_.x, pv_.y + 1.1f, pv_.z};
        V3 a{t.x - ch.x, t.y - ch.y, t.z - ch.z}; float l = std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z);
        if (l > .01f) e.rag.aimDir = V3{a.x / l, a.y / l, a.z / l};
    }
    e.rag.React(h);
    if (lethal) { e.stg = 0; e.rt = 0; }
}

void EnemySystem::UpdRag(Enemy& e, float dt) {
    euph::Rag& r = e.rag;
    if (!pv_.dead) {  // direção para o jogador (usada no "último tiro")
        V3 ch = r.p[euph::CHEST], t{pv_.x, pv_.y + 1.1f, pv_.z};
        V3 a{t.x - ch.x, t.y - ch.y, t.z - ch.z}; float l = std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z);
        if (l > .01f) r.aimDir = V3{a.x / l, a.y / l, a.z / l};
    }
    r.Step(dt, *map_, nav_);
    if (cars_) {   // corpos caídos / cambaleando também são empurrados pelo carro do jogador (sem rolar por cima do capô)
        for (int ci = 0; ci < cars_->Count(); ci++) {
            const Car& c = cars_->At(ci);
            if (!c.occupied || std::fabs(c.v) < 1.2f) continue;
            const V3 cv{-std::sin(c.yaw) * c.v, 0, -std::cos(c.yaw) * c.v};
            bool touched = false;
            for (int i = 0; i < euph::NP; i++) {
                if (r.p[i].y > c.y + 1.7f) continue;
                float bd = cars_->BoxDistance(c, r.p[i].x, r.p[i].z);
                if (bd < .2f) {
                    float ax = r.p[i].x - c.x, az = r.p[i].z - c.z, al = std::hypot(ax, az);
                    if (al > 1e-4f) { r.p[i].x += ax / al * (.2f - bd); r.p[i].z += az / al * (.2f - bd); }
                    V3 dv{(cv.x - r.v[i].x) * .55f, 0, (cv.z - r.v[i].z) * .55f};
                    r.Nudge(i, dv);
                    touched = true;
                }
            }
            if (touched && !e.dead && e.carCd <= 0 && std::fabs(c.v) > 4.f) {
                e.carCd = .5f;
                V3 dir{cv.x, 0, cv.z};
                HitEnemy(e, std::fabs(c.v) * .3f, nullptr, &dir, euph::Cause::Car, std::fabs(c.v));
            }
        }
    }
    e.x = r.p[euph::PELVIS].x; e.z = r.p[euph::PELVIS].z; e.yaw = r.DrawYaw();
    e.gyPrev = map_->HeightAt(e.x, e.z);
    float lv = r.TakeLanding();
    if (lv > 6.f && !e.dead) {  // pouso forte: dano de queda
        V3 dir{0, -1, 0};
        HitEnemy(e, (lv - 5.5f) * .6f, nullptr, &dir, euph::Cause::Fall, lv);
    }
    if (e.dead && r.LastStand() && r.gunHeld && !pv_.dead) {  // "último tiro": ainda atira enquanto tenta se equilibrar
        e.stg = 0; e.rt = 0; e.cool -= dt * e.cdm;
        if (e.cool <= 0 && e.ammo > 0 && e.rl <= 0) EFire(e, false, true, pv_.x, pv_.y + 1.1f, pv_.z, 2.8f);
    }
    if (!e.dead && r.Finished()) {  // recuperou o equilíbrio / levantou: a IA volta a mandar
        r.on = false; e.stg = 0; e.cool = std::max(e.cool, .35f); e.crw = 0; e.sm = 0;
        e.gyPrev = map_->HeightAt(e.x, e.z);
    }
}

// atropelamento pelo carro do jogador (policial em pé, fora do ragdoll)
void EnemySystem::CheckCars(Enemy& e) {
    for (int ci = 0; ci < cars_->Count(); ci++) {
        const Car& c = cars_->At(ci);
        if (!c.occupied || std::fabs(c.v) < 2.5f) continue;
        if (cars_->BoxDistance(c, e.x, e.z) < .45f) {
            V3 dir{-std::sin(c.yaw) * (c.v > 0 ? 1.f : -1.f), 0, -std::cos(c.yaw) * (c.v > 0 ? 1.f : -1.f)};
            float sp = std::fabs(c.v);
            HitEnemy(e, sp * .5f, nullptr, &dir, euph::Cause::Car, sp);
            return;
        }
    }
}

void EnemySystem::Blast(float x, float y, float z, float radius, float power) {
    if (!euph::Calibrated()) return;
    for (auto& e : e_) {
        float dx = e.x - x, dz = e.z - z, d = std::hypot(dx, dz);
        if (d > radius) continue;
        float k = 1.f - d / radius, dm = power * k;
        V3 dir{d > .01f ? dx / d : 0.f, .4f, d > .01f ? dz / d : 1.f};
        if (!e.dead) { e.hp -= dm * .5f; }
        bool lethal = !e.dead && e.hp <= 0;
        if (lethal) { e.dead = true; e.t = 0; kills++; cash += 60; if (onKill) onKill(); spawnQ_.push_back(2); }
        if (!e.rag.on) StartRag(e);
        euph::Hit h; h.cause = euph::Cause::Blast; h.dir = dir; h.speed = 3.f + power * k * 1.2f; h.lethal = lethal; h.pos = V3{x, y, z};
        e.rag.React(h);
        e.chase = true;
    }
}

bool EnemySystem::BulletHit(const V3& p, const V3& dir, float dmg) {
    if (!active_) return false;
    for (auto& e : e_) {
        if (e.dead) continue;
        float eg = map_->HeightAt(e.x, e.z);
        if (std::hypot(p.x - e.x, p.z - e.z) < .55f && p.y > eg && p.y < eg + (e.crw > .5f ? 1.4f : 2.08f)) {
            bool head = p.y - eg > (e.crw > .5f ? 1.f : 1.55f);
            V3 hp = p, hd = dir;
            HitEnemy(e, (head ? 2.f : 1.f) * dmg, &hp, &hd);
            return true;
        }
    }
    return false;
}

void EnemySystem::MeleeHit(float px, float pz, float yaw, float rng, float dmg) {
    if (!active_) return;
    float fx = -std::sin(yaw), fz = -std::cos(yaw);
    for (auto& e : e_) {
        if (e.dead) continue;
        float dx = e.x - px, dz = e.z - pz, d = std::max(.001f, std::hypot(dx, dz));
        if (d < rng + .4f && (dx * fx + dz * fz) / d > .3f) {
            V3 hp{e.x - dx / d * .3f, map_->HeightAt(e.x, e.z) + 1.2f, e.z - dz / d * .3f}, hd{dx / d, 0, dz / d};
            HitEnemy(e, dmg, &hp, &hd, euph::Cause::Melee);
        }
    }
}

void EnemySystem::StepBullets(float dt, CarSystem* cars) {
    for (int i = (int)b_.size() - 1; i >= 0; i--) {
        Bullet& q = b_[i];
        q.l -= dt;
        int n = (int)std::ceil(26 * dt / .3f);
        bool gone = false;
        for (int k = 0; k < n && !gone; k++) {
            q.p.x += q.v.x * dt / n; q.p.y += q.v.y * dt / n; q.p.z += q.v.z * dt / n;
            if (q.p.y <= map_->HeightAt(q.p.x, q.p.z) + .03f) { gone = true; break; }
            if (map_->PointInBox(q.p.x, q.p.y, q.p.z)) { gone = true; break; }
            if (cars && cars->CarAt(q.p) >= 0) { gone = true; break; }
            if (!pv_.dead && std::hypot(q.p.x - pv_.x, q.p.z - pv_.z) < .55f && q.p.y > pv_.y && q.p.y < pv_.y + (pv_.crouch ? 1.3f : 1.85f)) {
                if (onHurt) { float vl = std::hypot(q.v.x, q.v.z) + 1e-6f; onHurt(q.dm, q.p.y > pv_.y + (pv_.crouch ? 1.0f : 1.45f), q.v.x / vl, q.v.z / vl); }
                gone = true;
            }
        }
        if (gone || q.l <= 0) b_.erase(b_.begin() + i);
    }
}

// ---------------------------------------------------------------- viaturas ----------------------------------------------------------------
void EnemySystem::Dispatch(CarSystem& cars) {
    // acha a viatura parada mais "antiga" (a primeira da lista) que ainda não saiu
    for (int i = 0; i < cars.Count(); i++) {
        const Car& c = cars.At(i);
        if (!c.model || !c.model->police || c.occupied) continue;
        bool used = false;
        for (auto& p : pc_) if (p.car == i) used = true;
        if (used) continue;
        PCar pc; pc.car = i; pc.state = 1; pc.sx = c.x; pc.sz = c.z;
        pc_.push_back(pc);
        if (onToast) onToast("A policia saiu da delegacia!");
        return;
    }
}

void EnemySystem::SpawnCrew(PCar& pc, CarSystem& cars) {
    Car& c = cars.At(pc.car);
    pc.crew = true;
    for (int n = 0; n < 2; n++) {
        float ox, oz;
        CarSystem::LocalXZ(c, n == 0 ? -(c.model->hw + .9f) : (c.model->hw + .9f), c.model->seat.z, ox, oz);
        if (!map_->IsFree(ox, oz, .6f)) { ox = c.x + (n ? 3.f : -3.f); oz = c.z; }
        MkEnemy(ox, oz);
        Enemy& e = e_.back();
        e.type = 1; e.hp = e.hp0 = 5 * 1.0f; e.spd = 1; e.acc = 1.2f; e.cdm = .8f; e.dmg = .7f; e.ammo = kWT[1].mag;
        e.chase = true; e.lost = 2; e.lx = pv_.x; e.lz = pv_.z; e.rt = .4f + R01() * .4f; e.mode = kNone;
    }
}

bool EnemySystem::RoadPath(float x0, float z0, float x1, float z1, std::vector<XZ>& out) {
    const float S = 4.f;
    const int nx = (int)((MapSF::X1 - MapSF::X0) / S), nz = (int)((MapSF::Z1 - MapSF::Z0) / S);
    if (roadOk_.empty()) {
        roadOk_.assign(size_t(nx) * nz, 0);
        for (int j = 0; j < nz; j++)
            for (int i = 0; i < nx; i++) {
                float x = MapSF::X0 + (i + .5f) * S, z = MapSF::Z0 + (j + .5f) * S;
                roadOk_[size_t(j) * nx + i] = (map_->OnRoad(x, z) && map_->IsFree(x, z, 1.5f)) ? 1 : 0;
            }
        rg_.assign(size_t(nx) * nz, 0.f); rp_.assign(size_t(nx) * nz, -1); rv_.assign(size_t(nx) * nz, 0); rc_.assign(size_t(nx) * nz, 0);
    }
    auto cell = [&](float x, float z, int& ci, int& cj) {
        ci = std::max(0, std::min(nx - 1, (int)((x - MapSF::X0) / S))); cj = std::max(0, std::min(nz - 1, (int)((z - MapSF::Z0) / S)));
    };
    auto nearest = [&](float x, float z, int& oi, int& oj) {
        int ci, cj; cell(x, z, ci, cj);
        for (int r = 0; r < 14; r++)
            for (int dj = -r; dj <= r; dj++)
                for (int di = -r; di <= r; di++) {
                    if (std::max(std::abs(di), std::abs(dj)) != r) continue;
                    int a = ci + di, b2 = cj + dj;
                    if (a < 0 || b2 < 0 || a >= nx || b2 >= nz) continue;
                    if (roadOk_[size_t(b2) * nx + a]) { oi = a; oj = b2; return true; }
                }
        return false;
    };
    int si, sj, gi, gj;
    if (!nearest(x0, z0, si, sj) || !nearest(x1, z1, gi, gj)) return false;
    const int st = ++rstamp_, s0 = sj * nx + si, g0 = gj * nx + gi;
    using QE = std::pair<float, int>;
    std::priority_queue<QE, std::vector<QE>, std::greater<QE>> pq;
    rg_[s0] = 0; rv_[s0] = st; rp_[s0] = -1;
    pq.push({0.f, s0});
    int it = 0, bestI = s0;
    float bestH = 1e9f;
    bool found = false;
    while (!pq.empty() && it++ < 30000) {
        int cur = pq.top().second; pq.pop();
        if (rc_[cur] == st) continue;
        rc_[cur] = st;
        int ci = cur % nx, cj = cur / nx;
        float h0 = std::hypot((float)(ci - gi), (float)(cj - gj));
        if (h0 < bestH) { bestH = h0; bestI = cur; }
        if (cur == g0) { found = true; break; }
        for (int dj = -1; dj <= 1; dj++)
            for (int di = -1; di <= 1; di++) {
                if (!di && !dj) continue;
                int a = ci + di, b2 = cj + dj;
                if (a < 0 || b2 < 0 || a >= nx || b2 >= nz) continue;
                int ni2 = b2 * nx + a;
                if (!roadOk_[ni2] || rc_[ni2] == st) continue;
                if (di && dj && (!roadOk_[cj * nx + a] || !roadOk_[b2 * nx + ci])) continue;
                float ng = rg_[cur] + (di && dj ? 1.414f : 1.f);
                if (rv_[ni2] != st || ng < rg_[ni2]) { rv_[ni2] = st; rg_[ni2] = ng; rp_[ni2] = cur; pq.push({ng + std::hypot((float)(a - gi), (float)(b2 - gj)), ni2}); }
            }
    }
    int endI = found ? g0 : bestI;
    out.clear();
    for (int c2 = endI; c2 >= 0; c2 = rp_[c2]) out.push_back({MapSF::X0 + (c2 % nx + .5f) * S, MapSF::Z0 + (c2 / nx + .5f) * S});
    std::reverse(out.begin(), out.end());
    return out.size() >= 1;
}

void EnemySystem::UpdPCars(float dt, CarSystem& cars) {
    for (auto& pc : pc_) {
        if (pc.car < 0 || pc.car >= cars.Count()) continue;
        Car& c = cars.At(pc.car);
        if (c.occupied) { pc.state = 2; continue; }
        if (pc.state == 1) {
            pc.t += dt; pc.rt -= dt;
            float dx = pv_.x - c.x, dz = pv_.z - c.z, d = std::hypot(dx, dz);
            if (d <= 26 || pc.t > 90) { pc.state = 2; continue; }
            if (pc.path.empty() || pc.rt <= 0) { RoadPath(c.x, c.z, pv_.x, pv_.z, pc.path); pc.pi = 0; pc.rt = 5.f; }
            // persegue um ponto da rota ~10 m à frente
            while (pc.pi < (int)pc.path.size() - 1 && std::hypot(pc.path[pc.pi].x - c.x, pc.path[pc.pi].z - c.z) < 9.f) pc.pi++;
            float tx = pv_.x, tz = pv_.z;
            if (!pc.path.empty()) { tx = pc.path[pc.pi].x; tz = pc.path[pc.pi].z; }
            float want = std::atan2(-(tx - c.x), -(tz - c.z));
            float diff = AngDiff(c.yaw, want);
            float st = -std::max(-1.f, std::min(1.f, diff * 1.8f));
            float thr = std::fabs(diff) > 1.2f ? .3f : (std::fabs(diff) > .6f ? .55f : .9f);
            if (pc.rev > 0) { pc.rev -= dt; thr = -.8f; st = -st; }
            cars.Step(c, dt, thr, st, false, *map_);
            pc.stuck += dt;
            if (std::hypot(c.x - pc.sx, c.z - pc.sz) > 2.5f) { pc.sx = c.x; pc.sz = c.z; pc.stuck = 0; }
            if (pc.stuck > 2.5f) { pc.rev = 1.3f; pc.stuck = 0; pc.rt = 0; pc.sx = c.x; pc.sz = c.z; }
        } else if (pc.state == 2) {
            cars.Step(c, dt, 0, 0, true, *map_);
            if (!pc.crew) SpawnCrew(pc, cars);
        }
    }
}

// ---------------------------------------------------------------- laço principal + desenho ----------------------------------------------------------------
void EnemySystem::Update(float dt, CarSystem* cars) {
    if (!loaded_) return;
    dt = std::min(dt, .1f);
    cars_ = cars;
    pathBudget_ = 2;
    pSpd_ = std::hypot(pv_.x - pPx_, pv_.z - pPz_) / std::max(dt, .001f);
    pPx_ = pv_.x; pPz_ = pv_.z;
    if (!active_) { StepBullets(dt, cars); return; }
    // mantém ~18 inimigos vivos: o que morre volta em 2 s depois do corpo sumir
    int alive = 0;
    for (auto& e : e_) if (!e.dead) alive++;
    if (alive + (int)spawnQ_.size() < kTarget && e_.size() < 60) for (int i = alive + (int)spawnQ_.size(); i < kTarget; i++) SpawnOne(35);
    SquadTick(dt);
    for (auto& e : e_) UpdEnemy(e, dt);
    e_.erase(std::remove_if(e_.begin(), e_.end(), [](const Enemy& e) { return e.dead && e.t > 7; }), e_.end());
    for (int s = (int)spawnQ_.size() - 1; s >= 0; s--) { spawnQ_[s] -= dt; if (spawnQ_[s] <= 0) { spawnQ_.erase(spawnQ_.begin() + s); SpawnOne(35); } }
    if (cars) {
        UpdPCars(dt, *cars);
        if (kills > 0 && kills % kPolKills == 0 && lastDispatchKills_ != kills) { lastDispatchKills_ = kills; Dispatch(*cars); }
    }
    StepBullets(dt, cars);
}

namespace {
V3 RotYv(const V3& v, float a) { float c = std::cos(a), s = std::sin(a); return {v.x * c + v.z * s, v.y, -v.x * s + v.z * c}; }
V3 Addv(const V3& a, const V3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
V3 Lerpv(const V3& a, const V3& b, float t) { return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t}; }
float Lp(float a, float b, float t) { return a + (b - a) * t; }
}  // namespace

// Pose de mira do policial: o tronco gira para o jogador, a mão direita segura a arma e a esquerda apoia (ou recarrega).
// Sem alvo (patrulha / sem ter visto o jogador) a arma fica abaixada junto ao corpo. Usa o mesmo IK do jogador.
void EnemySystem::AimPose(Enemy& e, const V3& pos, float dt, float& gunYaw, float& gunPitch) {
    const bool crouched = e.cb > .5f;
    const bool aimOn = e.chase && e.mode != kHide && e.rl <= 0;
    e.ak += ((aimOn || e.fireT > 0 ? 1.f : 0.f) - e.ak) * std::min(1.f, dt * 10.f);
    const float ak = e.ak;
    float tdx = pv_.x - e.x, tdz = pv_.z - e.z;
    float dist = std::sqrt(tdx * tdx + tdz * tdz);
    float toT = std::atan2(-tdx, -tdz);
    float twT = (aimOn || e.fireT > 0) && dist > .3f ? std::max(-1.3f, std::min(1.3f, AngDiff(e.yaw, toT))) : 0.f;
    e.tw += (twT - e.tw) * std::min(1.f, dt * 14.f);
    const float psi = e.yaw + e.tw;
    float look = 0;
    if (dist > .5f) {
        float ty = pv_.y + (pv_.crouch ? .8f : 1.2f), sy = pos.y + (crouched ? .9f : 1.35f);
        look = std::max(-.7f, std::min(.7f, std::atan2(ty - sy, dist)));
    }
    ch_.TwistTorso(sp0_, sp1_, sp2_, head_, e.tw, look * (.5f + .5f * ak), psi, e.yaw);

    float gpBase = look * ak - .55f * (1 - ak);
    float gp = gpBase + e.kick * .12f;  // coice: o cano sobe a cada tiro
    gunYaw = psi; gunPitch = gp;
    const V3 Sp = ch_.NodeWorldPos(sp2_, pos, e.yaw, 1.f);
    M4 RG = M4Mul(M4RotY(psi), M4RotX(gp));
    auto G = [&](const V3& o) { return M4Dir(RG, o); };
    float rx = Lp(.14f, .09f, ak), ry = Lp(-.2f, -.03f, ak), rz = Lp(-.2f, -.25f, ak) + e.kick * .03f;
    V3 Rw = Addv(Sp, RotYv({rx, ry, rz}, psi));
    V3 Gp = Addv(Rw, G({0, .08f, -.06f}));
    V3 poleR = RotYv({.5f, -1, .35f}, psi), poleL = RotYv({-.5f, -1, .35f}, psi);
    ch_.ReachWorld(rArm_, rFore_, hand_, Rw, poleR, pos, e.yaw, 1.f);
    auto lg = [&](float x, float y, float z) { return Addv(Gp, G({x, y, z})); };
    V3 Lw = lg(0, -.045f, -.221f);
    if (e.rl > 0) {  // recarga: mão esquerda vai ao cinto e volta
        float tot = kWT[e.type].rl * 1.05f, ph = std::max(0.f, std::min(1.f, 1.f - e.rl / tot));
        V3 Bu = Addv(Sp, RotYv({-.2f, -.34f, -.08f}, psi)), Mw = lg(0, -.14f, 0);
        float a = ph < .25f ? SmoothStep(0, 1, ph / .25f) : ph > .75f ? 1.f - SmoothStep(0, 1, (ph - .75f) / .25f) : 1.f;
        Lw = Lerpv(Lw, ph < .5f ? Bu : Mw, a);
    }
    ch_.ReachWorld(lArm_, lFore_, lHand_, Lw, poleL, pos, e.yaw, 1.f);
    ch_.RefreshSkin();
}

// Veste o esqueleto com a pose do ragdoll (direções dos segmentos + posição do quadril). frac = quanto do ragdoll (1) contra a animação (0).
void EnemySystem::ApplyRagPose(const euph::Rag& r, const V3& pos, float yaw, float frac, float lift) {
    using namespace euph;
    auto dir = [&](int a, int b) { V3 d{r.p[b].x - r.p[a].x, r.p[b].y - r.p[a].y, r.p[b].z - r.p[a].z}; float l = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z); return l < 1e-5f ? V3{0, -1, 0} : V3{d.x / l, d.y / l, d.z / l}; };
    ch_.SetHipsWorld(V3{r.p[PELVIS].x, r.p[PELVIS].y + lift, r.p[PELVIS].z}, pos, yaw, frac);
    // frente do corpo (para a ponta dos pés)
    V3 rt = dir(L_HIP, R_HIP), up = dir(PELVIS, CHEST);
    V3 fw = Cross(up, rt); float fl = std::sqrt(fw.x * fw.x + fw.y * fw.y + fw.z * fw.z);
    if (fl > 1e-4f) fw = {fw.x / fl, fw.y / fl, fw.z / fl}; else fw = {0, 0, -1};
    V3 toe{fw.x * .9f, fw.y * .9f - .3f, fw.z * .9f};
    ch_.AimSegment(bUpLegL_, bLegL_, dir(L_HIP, L_KNEE), frac, yaw);
    ch_.AimSegment(bLegL_, bFootL_, dir(L_KNEE, L_FOOT), frac, yaw);
    ch_.AimSegment(bFootL_, bToeL_, toe, frac * .8f, yaw);
    ch_.AimSegment(bUpLegR_, bLegR_, dir(R_HIP, R_KNEE), frac, yaw);
    ch_.AimSegment(bLegR_, bFootR_, dir(R_KNEE, R_FOOT), frac, yaw);
    ch_.AimSegment(bFootR_, bToeR_, toe, frac * .8f, yaw);
    ch_.AimSegment(sp0_, sp1_, dir(PELVIS, SPINE), frac, yaw);
    ch_.AimSegment(sp1_, sp2_, dir(SPINE, CHEST), frac, yaw);
    ch_.AimSegment(sp2_, head_, dir(CHEST, HEAD), frac, yaw);
    ch_.AimSegment(head_, bHeadTop_, dir(CHEST, HEAD), frac * .7f, yaw);
    ch_.AimSegment(lArm_, lFore_, dir(L_SH, L_ELB), frac, yaw);
    ch_.AimSegment(lFore_, lHand_, dir(L_ELB, L_HAND), frac, yaw);
    ch_.AimSegment(rArm_, rFore_, dir(R_SH, R_ELB), frac, yaw);
    ch_.AimSegment(rFore_, hand_, dir(R_ELB, R_HAND), frac, yaw);
    ch_.RefreshSkin();
}

void EnemySystem::Draw(float time) {
    if (!loaded_) return;
    (void)time;
    for (auto& e : e_) {
        float gy = map_->HeightAt(e.x, e.z);
        float dxp = e.x - pv_.x, dzp = e.z - pv_.z;
        if (dxp * dxp + dzp * dzp > 110.f * 110.f) continue;
        const float dt = 1.f / 60.f;  // a pose avança por quadro de desenho (suficiente para animação)
        const bool rg = e.rag.on;
        const float rb = rg ? e.rag.Blend() : 0.f;
        float u = rg && e.dead ? 0.f : e.sm;
        e.cb += ((e.crw > .5f && !(rg && e.dead) ? 1.f : 0.f) - e.cb) * .15f;
        e.dw += (((e.dead && !rg) ? 1.f : 0.f) - e.dw) * .13f;
        float wi = 1 - Sm(.2f, 1.f, u), wr = Sm(3.2f, 5.f, u), ww = Sm(.2f, 1.f, u) * (1 - wr), cw = Sm(.2f, 1.2f, u), gw = 1 - e.dw;
        std::fill(weights_.begin(), weights_.end(), 0.f);
        weights_[cIdle_] = wi * (1 - e.cb) * gw; weights_[cWalk_] = ww * (1 - e.cb) * gw; weights_[cRun_] = wr * (1 - e.cb) * gw;
        weights_[cCrI_] = (1 - cw) * e.cb * gw; weights_[cCrW_] = cw * e.cb * gw; weights_[cDie_] = e.dw;
        float tot = 0;
        for (float w : weights_) tot += w;
        if (tot < 1e-4f) { weights_[cIdle_] = 1; tot = 1; }
        for (float& w : weights_) w /= tot;
        e.tIdle = Wrap(e.tIdle + dt, ch_.ClipDuration(cIdle_));
        e.tCrI = Wrap(e.tCrI + dt, ch_.ClipDuration(cCrI_));
        e.tWalk = Wrap(e.tWalk + dt * std::min(1.9f, std::max(.6f, .55f + u * .4f)), ch_.ClipDuration(cWalk_));
        e.tRun = Wrap(e.tRun + dt * std::min(2.2f, std::max(.9f, .85f + .14f * u)), ch_.ClipDuration(cRun_));
        e.tCrW = Wrap(e.tCrW + dt * std::min(1.6f, std::max(.6f, .5f + u * .45f)), ch_.ClipDuration(cCrW_));
        times_[cIdle_] = e.tIdle; times_[cWalk_] = e.tWalk; times_[cRun_] = e.tRun; times_[cCrI_] = e.tCrI; times_[cCrW_] = e.tCrW;
        times_[cDie_] = std::min(e.t, ch_.ClipDuration(cDie_));
        ch_.SetPose(weights_, times_, 0.f, e.dw);
        float f = e.flash > 0 ? 1.f : 0.f;
        ch_.SetTint(kTint[e.type][0] + f * .6f, kTint[e.type][1] * (1 - f * .6f), kTint[e.type][2] * (1 - f * .6f));
        V3 pos{e.x, gy, e.z};
        float yawD = e.yaw, ragLift = 0.f;
        if (rg) {  // o modelo é desenhado a partir da pélvis simulada
            const V3& pl = e.rag.p[euph::PELVIS];
            pos = V3{pl.x, map_->HeightAt(pl.x, pl.z), pl.z};
            yawD = e.rag.DrawYaw();
            ragLift = .05f;
        }
        float gunYaw = yawD, gunPitch = 0.f;
        const bool armed = e.dw < .5f && sp2_ >= 0 && rArm_ >= 0 && rFore_ >= 0 && lArm_ >= 0 && lFore_ >= 0 && lHand_ >= 0;
        if (armed && !(rg && rb > .98f)) AimPose(e, pos, dt, gunYaw, gunPitch);
        if (rg) {
            ApplyRagPose(e.rag, pos, yawD, rb, ragLift);
            const euph::Rag& r = e.rag;
            V3 d{r.p[euph::R_HAND].x - r.p[euph::R_ELB].x, r.p[euph::R_HAND].y - r.p[euph::R_ELB].y, r.p[euph::R_HAND].z - r.p[euph::R_ELB].z};
            float dl = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
            if (dl > 1e-4f) {
                float ry = std::atan2(-d.x, -d.z), rp = std::asin(std::max(-1.f, std::min(1.f, d.y / dl)));
                gunYaw += AngDiff(gunYaw, ry) * rb; gunPitch += (rp - gunPitch) * rb;
            }
        }
        ch_.Draw(pos, yawD, 1.0f);
        if (wp_ && e.dw < .85f) {
            int gun = e.type == 4 ? gunLmg_ : e.type == 3 ? gunSmg_ : e.type == 2 ? gunAk_ : gunPist_;
            if (rg && !e.rag.gunHeld) {
                wp_->DrawModel(gun, wp_->HeldMatrix(e.rag.gunP, e.rag.gunYaw, 0.f));  // arma caída no chão
            } else {
                V3 hand = ch_.NodeWorldPos(hand_, pos, yawD, 1.0f);
                wp_->DrawModel(gun, wp_->HeldMatrix(hand, gunYaw, gunPitch));
            }
        }
    }
    for (const auto& q : b_) DrawSphereEx(Vector3{q.p.x, q.p.y, q.p.z}, .05f, 4, 4, Color{255, 200, 60, 255});
}
