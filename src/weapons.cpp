#include "weapons.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "raymath.h"
#include "rl_conv.hpp"
#include "rlgl.h"

namespace {

// Cores dos materiais do JS: mM 0x33373d, mM2 0x4a4f57, mW 0xa0622d, mW2 0x7a4a22
const Color kMatColor[7] = {{0x33, 0x37, 0x3d, 255}, {0x4a, 0x4f, 0x57, 255}, {0xa0, 0x62, 0x2d, 255}, {0x7a, 0x4a, 0x22, 255},
                            {0x2a, 0x2d, 0x33, 255}, {0xd6, 0xa2, 0x3c, 255}, {0xb3, 0x24, 0x1e, 255}};  // 4 pente, 5 latão, 6 cartucho

struct Vtx {
    float p[3], n[3];
    unsigned char c[4];
};

void Shade(const V3& n, int mat, Vtx& v) {
    static const V3 L = {0.35f / 0.9f, 0.8f / 0.9f, 0.45f / 0.9f};  // direção fixa, só para dar volume
    float lam = std::max(0.f, Dot(n, L));
    float sh = 0.55f + 0.45f * lam;
    v.c[0] = (unsigned char)(kMatColor[mat].r * sh);
    v.c[1] = (unsigned char)(kMatColor[mat].g * sh);
    v.c[2] = (unsigned char)(kMatColor[mat].b * sh);
    v.c[3] = 255;
}

void PushTri(std::vector<Vtx>& out, const V3& a, const V3& b, const V3& c, const V3& n, int mat) {
    Vtx v;
    const V3* pts[3] = {&a, &b, &c};
    for (int i = 0; i < 3; i++) {
        v.p[0] = pts[i]->x; v.p[1] = pts[i]->y; v.p[2] = pts[i]->z;
        v.n[0] = n.x; v.n[1] = n.y; v.n[2] = n.z;
        Shade(n, mat, v);
        out.push_back(v);
    }
}

V3 Rx(const V3& p, float a) {
    float c = std::cos(a), s = std::sin(a);
    return {p.x, p.y * c - p.z * s, p.y * s + p.z * c};
}

// caixa (w,h,d) centrada em (x,y,z), girada rx em torno de X
void AddBox(std::vector<Vtx>& out, float w, float h, float d, int mat, float x, float y, float z, float rx) {
    float hx = w / 2, hy = h / 2, hz = d / 2;
    const V3 c[8] = {{-hx, -hy, -hz}, {hx, -hy, -hz}, {hx, hy, -hz}, {-hx, hy, -hz},
                     {-hx, -hy, hz},  {hx, -hy, hz},  {hx, hy, hz},  {-hx, hy, hz}};
    struct F { int a, b, c, d; V3 n; };
    const F faces[6] = {{4, 5, 6, 7, {0, 0, 1}}, {1, 0, 3, 2, {0, 0, -1}}, {5, 1, 2, 6, {1, 0, 0}},
                        {0, 4, 7, 3, {-1, 0, 0}}, {7, 6, 2, 3, {0, 1, 0}}, {0, 1, 5, 4, {0, -1, 0}}};
    for (const F& f : faces) {
        V3 p[4];
        const int idx[4] = {f.a, f.b, f.c, f.d};
        for (int i = 0; i < 4; i++) {
            V3 q = rx != 0 ? Rx(c[idx[i]], rx) : c[idx[i]];
            p[i] = {q.x + x, q.y + y, q.z + z};
        }
        V3 n = rx != 0 ? Rx(f.n, rx) : f.n;
        PushTri(out, p[0], p[1], p[2], n, mat);
        PushTri(out, p[0], p[2], p[3], n, mat);
    }
}

// cilindro com eixo ao longo de Z (o JS gira o cilindro por PI/2 em X)
void AddCyl(std::vector<Vtx>& out, float r, float len, int mat, float x, float y, float z) {
    const int N = 10;
    float h = len / 2;
    for (int i = 0; i < N; i++) {
        float a0 = 2 * kPi * i / N, a1 = 2 * kPi * (i + 1) / N;
        float c0 = std::cos(a0), s0 = std::sin(a0), c1 = std::cos(a1), s1 = std::sin(a1);
        V3 p0f{x + r * c0, y + r * s0, z + h}, p1f{x + r * c1, y + r * s1, z + h};
        V3 p0b{x + r * c0, y + r * s0, z - h}, p1b{x + r * c1, y + r * s1, z - h};
        V3 n0{c0, s0, 0}, n1{c1, s1, 0};
        PushTri(out, p0f, p0b, p1b, n0, mat);
        PushTri(out, p0f, p1b, p1f, n1, mat);
        V3 cf{x, y, z + h}, cb{x, y, z - h};
        PushTri(out, cf, p0f, p1f, V3{0, 0, 1}, mat);
        PushTri(out, cb, p1b, p0b, V3{0, 0, -1}, mat);
    }
}

Color SparkColor(int kind) {
    if (kind == 0) return Color{0xcd, 0xb9, 0x8a, 255};  // poeira (duM)
    if (kind == 2) return Color{0xb0, 0x10, 0x10, 255};  // sangue
    return Color{0xff, 0xc9, 0x4d, 255};                 // faísca (spM)
}

}  // namespace

// ================================ inventário ================================

bool WeaponSystem::Init() {
    Unload();
    BuildMeshes();
    mat_ = LoadMaterialDefault();
    loaded_ = true;
    Reset();
    return true;
}

namespace {
Mesh UploadVerts(const std::vector<Vtx>& v) {
    Mesh m{};
    m.vertexCount = (int)v.size();
    m.triangleCount = m.vertexCount / 3;
    m.vertices = (float*)MemAlloc(m.vertexCount * 3 * sizeof(float));
    m.normals = (float*)MemAlloc(m.vertexCount * 3 * sizeof(float));
    m.texcoords = (float*)MemAlloc(m.vertexCount * 2 * sizeof(float));
    m.colors = (unsigned char*)MemAlloc(m.vertexCount * 4);
    for (int i = 0; i < m.vertexCount; i++) {
        std::memcpy(&m.vertices[i * 3], v[i].p, 12);
        std::memcpy(&m.normals[i * 3], v[i].n, 12);
        std::memcpy(&m.colors[i * 4], v[i].c, 4);
    }
    UploadMesh(&m, false);
    return m;
}
}  // namespace

void WeaponSystem::BuildMeshes() {
    for (int w = 0; w < kNumWeapons && w < 16; w++) {
        const WeaponDef& d = kWeapons[w];
        const RA::Spec& sp = RA::SpecFor(d.key);
        for (int pass = 0; pass < 2; pass++) {  // 0 = completo, 1 = sem o pente
            std::vector<Vtx> v;
            for (int i = 0; i < d.nprims; i++) {
                if (pass == 1 && sp.hideA >= 0 && i >= sp.hideA && i <= sp.hideB) continue;
                const WPrim& p = d.prims[i];
                if (p.cyl) AddCyl(v, p.a, p.b, p.mat, p.x, p.y, p.z);
                else AddBox(v, p.a, p.b, p.c, p.mat, p.x, p.y, p.z, p.rx);
            }
            if (pass == 0 && sp.addMag)  // armas cujo modelo não trazia pente (DMR)
                AddBox(v, sp.propSize.x, sp.propSize.y, sp.propSize.z, 4, sp.well.x, sp.well.y + 0.005f, sp.well.z, sp.magTilt);
            (pass == 0 ? meshes_[w] : meshesNoMag_[w]) = UploadVerts(v);
        }
    }
    const int mats[3] = {4, 5, 6};
    for (int i = 0; i < 3; i++) {
        std::vector<Vtx> v;
        AddBox(v, 1, 1, 1, mats[i], 0, 0, 0, 0);
        unit_[i] = UploadVerts(v);
    }
}

void WeaponSystem::Unload() {
    if (loaded_) {
        for (int w = 0; w < kNumWeapons && w < 16; w++) { UnloadMesh(meshes_[w]); UnloadMesh(meshesNoMag_[w]); }
        for (auto& m : unit_) UnloadMesh(m);
        UnloadMaterial(mat_);
    }
    slots_.clear();
    bullets_.clear();
    sparks_.clear();
    debris_.clear();
    loaded_ = false;
}

void WeaponSystem::Reset() {
    slots_.clear();
    cur_ = 0;
    cool_ = rl_ = autoReloadT_ = 0;
    sinceShot_ = 99;
    flashT_ = 0;
    bullets_.clear();
    sparks_.clear();
    debris_.clear();
    rlTotal_ = 0;
    Give("ak");
}

bool WeaponSystem::Give(const std::string& key) {
    for (int i = 0; i < kNumWeapons; i++) {
        if (key != kWeapons[i].key) continue;
        for (auto& s : slots_)
            if (s.def == i) {  // já tem: completa pente e reserva
                s.cur = kWeapons[i].mag;
                s.res = kWeapons[i].reserve;
                return false;
            }
        slots_.push_back({i, kWeapons[i].mag, kWeapons[i].reserve});
        return true;
    }
    return false;
}

void WeaponSystem::GiveAll() {
    for (int i = 0; i < kNumWeapons; i++) Give(kWeapons[i].key);
}

int WeaponSystem::IndexOf(const std::string& key) const {
    for (int i = 0; i < kNumWeapons; i++)
        if (key == kWeapons[i].key) return i;
    return -1;
}
int WeaponSystem::SlotOf(const std::string& key) const {
    int d = IndexOf(key);
    for (size_t i = 0; i < slots_.size(); i++)
        if (slots_[i].def == d) return (int)i;
    return -1;
}
bool WeaponSystem::Has(const std::string& key) const { return SlotOf(key) >= 0; }
bool WeaponSystem::Buy(const std::string& key) {
    int d = IndexOf(key);
    if (d < 0 || Has(key)) return false;
    slots_.push_back({d, kWeapons[d].mag, kWeapons[d].mag * 3});
    Select((int)slots_.size() - 1);
    return true;
}
void WeaponSystem::DrawModel(int defIndex, const M4& model) const {
    if (!loaded_ || defIndex < 0 || defIndex >= kNumWeapons) return;
    rlDisableBackfaceCulling();
    DrawMesh(meshes_[defIndex], mat_, ToRayMatrix(model));
    rlEnableBackfaceCulling();
}

void WeaponSystem::Select(int slot) {
    if (slot < 0 || slot >= Count() || slot == cur_) return;
    cur_ = slot;
    rl_ = 0;  // trocar cancela a recarga
    autoReloadT_ = 0;
    cool_ = std::max(cool_, 0.25f);
}

void WeaponSystem::AddKillAmmo() {
    if (Count() == 0) return;
    const WeaponDef& d = Def();
    if (d.melee) return;
    WeaponState& s = slots_[cur_];
    s.res = std::min(d.mag * 6, s.res + (int)std::ceil(d.mag * 0.2f));
}

void WeaponSystem::StartReload() {
    WeaponState& s = slots_[cur_];
    const WeaponDef& d = Def();
    if (d.melee || rl_ > 0 || s.cur >= d.mag) return;
    if (s.res <= 0) {
        message = "Sem municao reserva!";
        messageT = 1.5f;
        return;
    }
    rlEmpty_ = s.cur <= 0;
    rlShells_ = std::max(1, std::min(d.mag - s.cur, s.res));
    rlTotal_ = d.reloadTime * RA::TimeFactor(RA::SpecFor(d.key), rlEmpty_, rlShells_, d.mag);
    rl_ = rlTotal_;
}

// ================================ tiro ================================

FireResult WeaponSystem::Fire(const V3& muzzle, const V3& aim, float ads, bool crouch) {
    FireResult r;
    if (Count() == 0 || cool_ > 0) return r;
    WeaponState& s = slots_[cur_];
    const WeaponDef& d = Def();

    if (d.melee) {  // golpe: cadência e callback (os inimigos entram no marco 5)
        cool_ = std::max(cool_, d.rate);
        V3 fw{aim.x - muzzle.x, aim.y - muzzle.y, aim.z - muzzle.z};
        float l = std::sqrt(Dot(fw, fw));
        if (l > 1e-5f) fw = {fw.x / l, fw.y / l, fw.z / l};
        if (onMelee) onMelee(muzzle, fw, d.range, d.dmg * dmgMul);
        sinceShot_ = 0;
        r.fired = r.melee = true;
        return r;
    }
    if (rl_ > 0) return r;
    if (s.cur <= 0) {
        if (s.res > 0) StartReload();
        else if (noAmmoT_ <= 0) {
            message = "Sem municao!";
            messageT = 1.5f;
            noAmmoT_ = 0.9f;
        }
        return r;
    }

    s.cur--;
    if (s.cur == 0 && s.res > 0) autoReloadT_ = 0.35f;  // setTimeout(startReload, 350) do JS
    cool_ = std::max(cool_, d.rate);
    sinceShot_ = 0;
    flashT_ = 0.05f;
    lastMuzzle_ = muzzle;

    r.kickPitch = (0.004f + Rand01() * 0.004f) * d.recoil;
    r.kickYaw = (Rand01() - 0.5f) * 0.004f * d.recoil;

    // shoot1: um tiro por balim; cada um com seu espalhamento
    const float S = d.spread * (1.f - ads * 0.65f) * (crouch ? 0.8f : 1.f);
    for (int i = 0; i < d.pellets; i++) {
        V3 fw{aim.x - muzzle.x, aim.y - muzzle.y, aim.z - muzzle.z};
        float l = std::sqrt(Dot(fw, fw));
        if (l < 1e-5f) fw = {0, 0, -1};
        else fw = {fw.x / l, fw.y / l, fw.z / l};
        fw.x += (Rand01() - 0.5f) * S;
        fw.y += (Rand01() - 0.5f) * S;
        fw.z += (Rand01() - 0.5f) * S;
        l = std::sqrt(Dot(fw, fw));
        fw = {fw.x / l, fw.y / l, fw.z / l};
        Bullet b;
        b.pos = {muzzle.x + fw.x * 0.3f, muzzle.y + fw.y * 0.3f, muzzle.z + fw.z * 0.3f};
        b.vel = {fw.x * kBulletSpeed, fw.y * kBulletSpeed, fw.z * kBulletSpeed};
        b.dmg = d.dmg * dmgMul;
        bullets_.push_back(b);
        lastDir_ = fw;
    }
    EjectCasing();
    r.fired = true;
    return r;
}

void WeaponSystem::Burst(const V3& p, int kind) {
    const int n = 5;  // [3,5,7][qualidade média]
    for (int i = 0; i < n; i++) {
        Spark s;
        s.pos = p;
        s.vel = {(Rand01() - 0.5f) * 4.f, Rand01() * 4.f, (Rand01() - 0.5f) * 4.f};
        s.life = 0.4f;
        s.kind = kind;
        sparks_.push_back(s);
    }
}

void WeaponSystem::Update(float dt, const MapSF& map, const CarSystem* cars, const EnemyHitFn& enemyHit) {
    dt = std::min(0.1f, std::max(0.0001f, dt));
    cool_ = std::max(0.f, cool_ - dt);
    sinceShot_ += dt;
    if (flashT_ > 0) flashT_ -= dt;
    if (noAmmoT_ > 0) noAmmoT_ -= dt;
    if (messageT > 0) messageT -= dt;
    if (hitMarkT > 0) hitMarkT -= dt;

    if (autoReloadT_ > 0) {
        autoReloadT_ -= dt;
        if (autoReloadT_ <= 0) StartReload();
    }
    if (rl_ > 0 && Count() > 0) {
        const float p0 = ReloadProgress();
        rl_ -= dt;
        const float p1 = rl_ <= 0 ? 1.f : ReloadProgress();
        int nSh = 0;
        const int ev = RA::Events(CurSpec(), p0, p1, rlEmpty_, rlShells_, &nSh);
        if (ev) OnReloadEvents(ev, nSh);
        if (rl_ <= 0) {
            rl_ = 0;
            WeaponState& s = slots_[cur_];
            int n = std::min(Def().mag - s.cur, s.res);
            s.cur += n;
            s.res -= n;
        }
    }

    // objetos soltos: gravidade, quique no chão, somem com o tempo
    for (int i = (int)debris_.size() - 1; i >= 0; i--) {
        Debris& q = debris_[i];
        q.life -= dt;
        if (q.life <= 0) { debris_.erase(debris_.begin() + i); continue; }
        if (q.rest) continue;
        q.vel.y -= 14.f * dt;
        q.pos.x += q.vel.x * dt;
        q.pos.y += q.vel.y * dt;
        q.pos.z += q.vel.z * dt;
        q.ang.x += q.angVel.x * dt;
        q.ang.y += q.angVel.y * dt;
        q.ang.z += q.angVel.z * dt;
        const float gy = map.HeightAt(q.pos.x, q.pos.z) + q.size.y * 0.5f;
        if (q.pos.y < gy) {
            q.pos.y = gy;
            if (q.vel.y < -0.7f) {  // quica, perdendo energia e giro
                q.vel.y = -q.vel.y * 0.32f;
                q.vel.x *= 0.55f;
                q.vel.z *= 0.55f;
                q.angVel.x *= 0.5f; q.angVel.y *= 0.5f; q.angVel.z *= 0.5f;
            } else {  // parou: deita no chão
                q.rest = true;
                q.vel = {0, 0, 0};
                q.ang.x = 0; q.ang.z = 0;
            }
        }
    }
    anchors_ = false;  // as posições valem só para este quadro

    // stepFx: balas em passos de ~0,3 m
    for (int i = (int)bullets_.size() - 1; i >= 0; i--) {
        Bullet& b = bullets_[i];
        b.age += dt;
        int n = (int)std::ceil(kBulletSpeed * dt / 0.3f);
        int hit = kHitNone;
        V3 dir{b.vel.x / kBulletSpeed, b.vel.y / kBulletSpeed, b.vel.z / kBulletSpeed};
        for (int s = 0; s < n && !hit; s++) {
            b.pos.x += b.vel.x * dt / n;
            b.pos.y += b.vel.y * dt / n;
            b.pos.z += b.vel.z * dt / n;
            if (b.pos.y <= map.HeightAt(b.pos.x, b.pos.z) + 0.03f) { hit = kHitGround; break; }
            if (map.PointInBox(b.pos.x, b.pos.y, b.pos.z)) { hit = kHitBox; break; }
            if (cars && cars->CarAt(b.pos) >= 0) { hit = kHitCar; break; }
            if (enemyHit && enemyHit(b.pos, dir, b.dmg)) { hit = kHitEnemy; break; }
        }
        if (hit) {
            Burst(b.pos, hit == kHitGround ? 0 : (hit == kHitEnemy ? 2 : 1));
            lastHit = hit;
            hitMarkT = 0.15f;
        }
        if (hit || b.age > 1.8f || std::fabs(b.pos.x) > 230 || std::fabs(b.pos.z) > 330)
            bullets_.erase(bullets_.begin() + i);
    }
    for (int i = (int)sparks_.size() - 1; i >= 0; i--) {
        Spark& q = sparks_[i];
        q.life -= dt;
        q.vel.y -= 12.f * dt;
        q.pos.x += q.vel.x * dt;
        q.pos.y += q.vel.y * dt;
        q.pos.z += q.vel.z * dt;
        if (q.life <= 0) sparks_.erase(sparks_.begin() + i);
    }
}

// ================================ recarga: objetos soltos e eventos ================================

void WeaponSystem::SpawnDebris(int kind, const V3& p, const V3& v, const V3& size, float life) {
    if (debris_.size() >= 48) debris_.erase(debris_.begin());
    Debris d;
    d.kind = kind;
    d.pos = p;
    d.vel = v;
    d.size = size;
    d.ang = {Rand01() * 6.28f, Rand01() * 6.28f, Rand01() * 6.28f};
    d.angVel = {(Rand01() - 0.5f) * 14.f, (Rand01() - 0.5f) * 8.f, (Rand01() - 0.5f) * 14.f};
    d.life = d.maxLife = life;
    debris_.push_back(d);
}

void WeaponSystem::OnReloadEvents(int ev, int nShells) {
    (void)nShells;
    const RA::Spec& sp = CurSpec();
    const float S = kHeldScale;
    // eixos da arma no mundo
    V3 left = M4Dir(held_, V3{-1, 0, 0});
    auto nz = [](V3 v) { float l = std::sqrt(Dot(v, v)); return l > 1e-6f ? V3{v.x / l, v.y / l, v.z / l} : V3{0, 1, 0}; };
    left = nz(left);
    if (ev & RA::kEvOut && anchors_) {
        const V3 sz{sp.propSize.x * S, sp.propSize.y * S, sp.propSize.z * S};
        if (sp.kind == RA::kPistol) {  // a trava solta e o pente cai reto pelo cabo
            V3 p = M4Point(held_, V3{sp.well.x, sp.well.y - 0.03f, sp.well.z});
            SpawnDebris(0, p, V3{(Rand01() - 0.5f) * 0.4f, -0.8f, (Rand01() - 0.5f) * 0.4f}, sz, 7.f);
        } else {  // a mão joga o pente para o lado
            const float k = 2.0f + Rand01() * 1.2f;
            V3 v{left.x * k, left.y * k + 1.4f, left.z * k};
            SpawnDebris(0, leftHand_, v, sz, 7.f);
        }
    }
    if (ev & RA::kEvDump && anchors_) {  // revólver: as 6 cápsulas saem do tambor
        const V3 c = M4Point(held_, sp.well);
        for (int i = 0; i < kWeapons[slots_[cur_].def].mag; i++)
            SpawnDebris(1, c, V3{left.x * (0.6f + Rand01()) + (Rand01() - 0.5f) * 0.8f, -0.3f - Rand01(), left.z * (0.6f + Rand01()) + (Rand01() - 0.5f) * 0.8f},
                        V3{0.012f, 0.012f, 0.04f}, 4.f);
    }
    if (ev && onReloadEvent) {
        for (int bit : {RA::kEvOut, RA::kEvIn, RA::kEvRack, RA::kEvShell, RA::kEvDump})
            if (ev & bit) onReloadEvent(bit);
    }
}

void WeaponSystem::EjectCasing() {
    if (!anchors_ || Count() == 0) return;
    const RA::Spec& sp = CurSpec();
    if (!sp.casings) return;
    V3 right = M4Dir(held_, V3{1, 0, 0}), up = M4Dir(held_, V3{0, 1, 0}), back = M4Dir(held_, V3{0, 0, 1});
    auto nz = [](V3 v) { float l = std::sqrt(Dot(v, v)); return l > 1e-6f ? V3{v.x / l, v.y / l, v.z / l} : V3{0, 1, 0}; };
    right = nz(right); up = nz(up); back = nz(back);
    const V3 p = M4Point(held_, V3{sp.bolt.x + 0.02f, sp.bolt.y, sp.bolt.z});
    const float a = 1.8f + Rand01() * 1.2f, b = 1.0f + Rand01() * 1.0f, c = 0.2f + Rand01() * 0.6f;
    SpawnDebris(1, p, V3{right.x * a + up.x * b + back.x * c, right.y * a + up.y * b + back.y * c, right.z * a + up.z * b + back.z * c},
                V3{0.012f, 0.012f, 0.04f}, 3.f);
}

// ================================ desenho ================================

void WeaponSystem::DrawWorld() const {
    if (loaded_ && !debris_.empty()) {
        rlDisableBackfaceCulling();
        for (const auto& q : debris_) {
            const float fade = std::min(1.f, q.life / 1.0f);  // encolhe no último segundo
            const V3 sz{q.size.x * fade, q.size.y * fade, q.size.z * fade};
            M4 S = M4Identity();
            S.m[0] = sz.x; S.m[5] = sz.y; S.m[10] = sz.z;
            M4 R = M4Mul(M4RotY(q.ang.y), M4Mul(M4RotX(q.ang.x), M4RotZ(q.ang.z)));
            DrawMesh(unit_[q.kind == 0 ? 0 : (q.kind == 1 ? 1 : 2)], mat_, ToRayMatrix(M4Mul(M4Translate(q.pos), M4Mul(R, S))));
        }
        rlEnableBackfaceCulling();
    }
    for (const auto& q : sparks_) {
        float sc = std::max(0.01f, q.life / 0.4f) * 0.06f;
        DrawCube(Vector3{q.pos.x, q.pos.y, q.pos.z}, sc, sc, sc, SparkColor(q.kind));
    }
    BeginBlendMode(BLEND_ADDITIVE);
    for (const auto& b : bullets_) {  // traçante: cilindro fino de 0,7 m (bGeo do JS)
        V3 d{b.vel.x / kBulletSpeed, b.vel.y / kBulletSpeed, b.vel.z / kBulletSpeed};
        Vector3 a{b.pos.x - d.x * 0.35f, b.pos.y - d.y * 0.35f, b.pos.z - d.z * 0.35f};
        Vector3 e{b.pos.x + d.x * 0.35f, b.pos.y + d.y * 0.35f, b.pos.z + d.z * 0.35f};
        DrawCylinderEx(a, e, 0.013f, 0.013f, 6, Color{0xff, 0xe0, 0x8a, 242});
    }
    if (flashT_ > 0) {  // clarão da boca (fm do JS: 0xffd27a aditivo)
        float k = 0.10f + 0.06f * (flashT_ / 0.05f);
        DrawSphere(Vector3{lastMuzzle_.x, lastMuzzle_.y, lastMuzzle_.z}, k, Color{0xff, 0xd2, 0x7a, 230});
    }
    EndBlendMode();
}

M4 WeaponSystem::HeldMatrix(const V3& handPos, float yaw, float pitch, float roll) const {
    M4 r = M4Mul(M4RotY(yaw), M4Mul(M4RotX(pitch), M4RotZ(roll)));  // a arma aponta para -Z local
    M4 s = M4Identity();
    s.m[0] = s.m[5] = s.m[10] = kHeldScale;
    return M4Mul(M4Translate(handPos), M4Mul(r, s));
}

V3 WeaponSystem::MuzzleWorld(const M4& held) const {
    if (Count() == 0) return {held.m[12], held.m[13], held.m[14]};
    return M4Point(held, V3{0.f, 0.012f, Def().muzzleZ});
}

void WeaponSystem::DrawHeld(const M4& model, bool hideMag) const {
    if (!loaded_ || Count() == 0) return;
    rlDisableBackfaceCulling();
    const int d = slots_[cur_].def;
    DrawMesh(hideMag ? meshesNoMag_[d] : meshes_[d], mat_, ToRayMatrix(model));
    rlEnableBackfaceCulling();
}

// pente / cartucho / carregador rápido na mão esquerda: mesma orientação da arma, no tamanho do modelo
void WeaponSystem::DrawReloadProp(int prop, const V3& pos, const M4& held) const {
    if (!loaded_ || Count() == 0 || prop == RA::kPropNone) return;
    const RA::Spec& sp = CurSpec();
    const float S = kHeldScale;
    M4 m = held;  // tira escala e posição: fica só a rotação
    for (int c = 0; c < 3; c++) {
        float l = std::sqrt(m.m[c * 4] * m.m[c * 4] + m.m[c * 4 + 1] * m.m[c * 4 + 1] + m.m[c * 4 + 2] * m.m[c * 4 + 2]);
        if (l > 1e-6f) for (int r = 0; r < 3; r++) m.m[c * 4 + r] /= l;
    }
    m.m[12] = pos.x; m.m[13] = pos.y; m.m[14] = pos.z;
    V3 sz{sp.propSize.x * S, sp.propSize.y * S, sp.propSize.z * S};
    int mesh = 0;
    if (prop == RA::kPropShell) { mesh = (sp.kind == RA::kBolt) ? 1 : 2; }
    else if (prop == RA::kPropLoader) { mesh = 1; sz = {sz.x * 1.8f, sz.y * 1.8f, sz.z}; }
    M4 sc = M4Identity();
    sc.m[0] = sz.x; sc.m[5] = sz.y; sc.m[10] = sz.z;
    M4 tilt = (prop == RA::kPropOldMag || prop == RA::kPropNewMag) ? M4RotX(sp.magTilt) : M4Identity();
    rlDisableBackfaceCulling();
    DrawMesh(unit_[mesh], mat_, ToRayMatrix(M4Mul(m, M4Mul(tilt, sc))));
    rlEnableBackfaceCulling();
}

V3 WeaponSystem::AimPoint(const V3& cam, const V3& dir, float minDist, const MapSF& map, const CarSystem* cars) {
    const float kMax = 120.f, step = 0.5f;
    for (float t = std::max(0.f, minDist); t < kMax; t += step) {
        V3 p{cam.x + dir.x * t, cam.y + dir.y * t, cam.z + dir.z * t};
        if (p.y <= map.HeightAt(p.x, p.z) + 0.03f || map.PointInBox(p.x, p.y, p.z) || (cars && cars->CarAt(p) >= 0)) return p;
    }
    return {cam.x + dir.x * kMax, cam.y + dir.y * kMax, cam.z + dir.z * kMax};
}
