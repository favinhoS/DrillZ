#include "world.hpp"

#include <algorithm>
#include <cmath>

bool WorldItems::RandSpot(float& x, float& z, float r) {
    for (int i = 0; i < 80; i++) {
        x = MapSF::X0 + R01() * (MapSF::X1 - MapSF::X0); z = MapSF::Z0 + R01() * (MapSF::Z1 - MapSF::Z0);
        if (map_->IsFree(x, z, r)) return true;
    }
    return false;
}

void WorldItems::Init(const MapSF& map, const WeaponSystem* weapons) {
    map_ = &map; wp_ = weapons;
    Reset();
}

void WorldItems::Reset() {
    picks_.clear(); fl_.clear(); smoke_.clear();
    has_ = false; nextDrop_ = 0;
    float x, z;
    // 46 armas espalhadas, 8 kits, 6 coletes, 4 capacetes e um sinalizador para o primeiro airdrop
    for (int i = 0; i < 46; i++) if (RandSpot(x, z, 1.4f)) picks_.push_back({kWeapon, (int)(R01() * kNumWeapons) % kNumWeapons, x, z});
    for (int i = 0; i < 8; i++) if (RandSpot(x, z, 1.4f)) picks_.push_back({kKit, -1, x, z});
    for (int i = 0; i < 6; i++) if (RandSpot(x, z, 1.4f)) picks_.push_back({kArmor, -1, x, z});
    for (int i = 0; i < 4; i++) if (RandSpot(x, z, 1.4f)) picks_.push_back({kHelmet, -1, x, z});
    if (RandSpot(x, z, 1.4f)) picks_.push_back({kFlare, -1, x, z});
}

bool WorldItems::ThrowFlare(const V3& o, const V3& d) {
    if (has_ || !fl_.empty()) return false;  // um airdrop por vez
    fl_.push_back({o, {d.x * 12, d.y * 12 + 4.5f, d.z * 12}, 0, false, 0});
    return true;
}

void WorldItems::Land(const V3& p) {
    crate_ = Crate{};
    crate_.x = p.x; crate_.z = p.z; crate_.gy = map_->HeightAt(p.x, p.z); crate_.y = crate_.gy + 70;
    float r = R01();
    crate_.type = r < .6f ? 0 : (r < .9f ? 1 : 2);
    crate_.vy = 3 + R01() * 4;
    has_ = true;
    if (onToast) onToast("Airdrop chegando! Va ate a caixa vermelha.");
}

void WorldItems::Update(float dt, float px, float pz, bool dead) {
    if (!map_) return;
    // itens no chão
    if (!dead) {
        for (auto& p : picks_) {
            if (p.taken) { if (p.kind == kFlare) { p.respawn -= dt; if (p.respawn <= 0) { float x, z; if (RandSpot(x, z, 1.4f)) { p.x = x; p.z = z; p.taken = false; } else p.respawn = 5; } } continue; }
            if (std::hypot(px - p.x, pz - p.z) > 1.7f) continue;
            p.taken = true;
            if (p.kind == kFlare) p.respawn = 200;
            switch (p.kind) {
                case kWeapon: if (onWeapon) onWeapon(kWeapons[p.def].key); break;
                case kKit: if (onKit) onKit(); break;
                case kArmor: if (onArmor) onArmor(); break;
                case kHelmet: if (onHelmet) onHelmet(); break;
                case kFlare: if (onFlare) onFlare(); break;
            }
        }
    }
    // sinalizador jogado: parábola, quica 2 vezes, vira fumaça e chama o airdrop
    for (int i = (int)fl_.size() - 1; i >= 0; i--) {
        Flare& f = fl_[i];
        f.t += dt;
        if (!f.landed) {
            f.v.y -= 20 * dt;
            f.p.x += f.v.x * dt; f.p.y += f.v.y * dt; f.p.z += f.v.z * dt;
            float gy = map_->HeightAt(f.p.x, f.p.z);
            if (f.p.y <= gy + .1f) {
                f.p.y = gy + .1f;
                if (f.bounces++ < 2) { f.v.y = -f.v.y * .35f; f.v.x *= .6f; f.v.z *= .6f; }
                else { f.landed = true; f.t = 0; }
            }
        } else if (f.t > 2.5f) { Land(f.p); fl_.erase(fl_.begin() + i); }
    }
    if (has_) {
        crate_.t += dt;
        if (crate_.state == 0) {
            crate_.y -= crate_.vy * dt;
            if (crate_.y <= crate_.gy + .5f) { crate_.y = crate_.gy + .5f; crate_.state = 1; }
        } else if (crate_.state == 2) {
            crate_.ot += dt;
            if (crate_.ot > 6) { has_ = false; }
        } else if (crate_.t > 150) has_ = false;
        if (R01() < dt * 12) smoke_.push_back({{crate_.x, crate_.gy + .2f, crate_.z}, 0, 3 + R01(), (R01() - .4f) * .6f, (R01() - .5f) * .6f});
    }
    for (int i = (int)smoke_.size() - 1; i >= 0; i--) {
        smoke_[i].l += dt; smoke_[i].p.y += dt * 2.2f; smoke_[i].p.x += smoke_[i].vx * dt; smoke_[i].p.z += smoke_[i].vz * dt;
        if (smoke_[i].l > smoke_[i].L) smoke_.erase(smoke_.begin() + i);
    }
}

bool WorldItems::OpenCrate(CrateLoot& out) {
    if (!has_ || crate_.state != 1) return false;
    crate_.state = 2; crate_.ot = 0;
    out.type = crate_.type;
    out.newWeapons = crate_.type == 2 ? 2 : 1;
    out.magMul = crate_.type == 2 ? 4.f : (crate_.type == 1 ? 3.f : 1.5f);
    out.armor = crate_.type == 0 ? 0 : (crate_.type == 2 ? 100 : 70);
    out.helmet = crate_.type == 0 ? 0 : (crate_.type == 2 ? 100 : 60);
    out.kits = crate_.type == 2 ? 2 : 1;
    return true;
}

void WorldItems::Draw(float time) {
    if (!map_) return;
    for (const auto& p : picks_) {
        if (p.taken) continue;
        float gy = map_->HeightAt(p.x, p.z);
        Vector3 c{p.x, gy + .55f + std::sin(time * 2 + p.x) * .08f, p.z};
        switch (p.kind) {
            case kWeapon: {
                M4 m = M4Mul(M4Translate({c.x, c.y, c.z}), M4Mul(M4RotY(time * 1.2f), M4FromTRS({0, 0, 0}, {0, 0, 0, 1}, {1.3f, 1.3f, 1.3f})));
                if (wp_) wp_->DrawModel(p.def, m);
                break;
            }
            case kKit: DrawCube(c, .45f, .3f, .3f, WHITE); DrawCube(c, .12f, .31f, .31f, RED); DrawCube(c, .46f, .31f, .1f, RED); break;
            case kArmor: DrawCube(c, .5f, .55f, .25f, Color{40, 90, 160, 255}); break;
            case kHelmet: DrawSphereEx(c, .22f, 6, 6, Color{60, 70, 50, 255}); break;
            case kFlare: DrawCylinder(c, .06f, .06f, .5f, 8, Color{255, 60, 40, 255}); DrawSphereEx(Vector3{c.x, c.y + .3f, c.z}, .09f, 4, 4, Color{255, 220, 120, 255}); break;
        }
        DrawCylinder(Vector3{p.x, gy + .02f, p.z}, .5f, .5f, .02f, 12, Color{255, 255, 255, 60});
    }
    for (const auto& f : fl_) {
        DrawSphereEx(Vector3{f.p.x, f.p.y + .05f, f.p.z}, .1f, 4, 4, Color{255, 40, 30, 255});
        if (f.landed) DrawCylinder(Vector3{f.p.x, f.p.y, f.p.z}, .05f, .35f, 6.f, 8, Color{255, 40, 40, 90});
    }
    if (has_) {
        Vector3 c{crate_.x, crate_.y, crate_.z};
        if (crate_.state == 0) {  // paraquedas
            DrawSphereEx(Vector3{c.x, c.y + 3.6f, c.z}, 2.4f, 6, 8, Color{235, 120, 30, 255});
            DrawLine3D(Vector3{c.x - 1.5f, c.y + 2.4f, c.z}, Vector3{c.x - .4f, c.y + .5f, c.z}, WHITE);
            DrawLine3D(Vector3{c.x + 1.5f, c.y + 2.4f, c.z}, Vector3{c.x + .4f, c.y + .5f, c.z}, WHITE);
        }
        Color cc = crate_.type == 2 ? Color{210, 170, 40, 255} : (crate_.type == 1 ? Color{70, 95, 45, 255} : Color{140, 100, 60, 255});
        DrawCube(c, 1.1f, 1.0f, 1.1f, cc);
        DrawCubeWires(c, 1.12f, 1.02f, 1.12f, BLACK);
        if (crate_.state == 2) DrawCube(Vector3{c.x, c.y + .7f, c.z}, 1.1f, .12f, 1.1f, cc);  // tampa aberta
        // feixe vermelho para achar a caixa de longe
        DrawCylinder(Vector3{c.x, crate_.gy, c.z}, .08f, .08f, 80.f, 6, Color{255, 40, 40, 60});
    }
    for (const auto& s : smoke_) {
        float u = s.l / s.L;
        DrawSphereEx(Vector3{s.p.x, s.p.y, s.p.z}, .25f + u * 1.2f, 4, 4, Color{255, 70, 60, (unsigned char)((1 - u) * 150)});
    }
}
