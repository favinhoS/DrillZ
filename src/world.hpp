// Itens do mundo: armas no chão, kits, coletes, sinalizador e caixa de airdrop (porte de stepWp / addPick / throwFlare / stepDrop / openCrate).
#pragma once
#include <functional>
#include <string>
#include <vector>

#include "map_sf.hpp"
#include "math3d.hpp"
#include "raylib.h"
#include "weapons.hpp"

struct CrateLoot {
    int type = 0;  // 0 comum, 1 militar, 2 especial
    int newWeapons = 2;
    float magMul = 1.5f;
    int armor = 0, helmet = 0, kits = 1;
};

class WorldItems {
public:
    enum Kind { kWeapon, kKit, kArmor, kHelmet, kFlare };
    struct Pick { Kind kind; int def = -1; float x = 0, z = 0; bool taken = false; float respawn = 0; };
    struct Flare { V3 p, v; int bounces = 0; bool landed = false; float t = 0; };
    struct Crate { float x = 0, z = 0, y = 0, gy = 0, vy = 5; int type = 0; int state = 0; float t = 0, ot = 0; };  // 0 caindo, 1 pronta, 2 aberta

    void Init(const MapSF& map, const WeaponSystem* weapons);
    void Reset();
    // retorna o que o jogador pegou neste quadro (callbacks)
    void Update(float dt, float px, float pz, bool dead);
    bool ThrowFlare(const V3& origin, const V3& dir);
    bool CrateReady(float px, float pz) const { return crate_.state == 1 && has_ && std::hypot(px - crate_.x, pz - crate_.z) <= 3.4f; }
    bool OpenCrate(CrateLoot& out);
    void Draw(float time);
    const Crate* crate() const { return has_ ? &crate_ : nullptr; }
    const std::vector<Pick>& picks() const { return picks_; }
    const std::vector<Flare>& flares() const { return fl_; }

    std::function<void(const std::string& key)> onWeapon;
    std::function<void()> onKit, onArmor, onHelmet, onFlare;
    std::function<void(const std::string&)> onToast;

private:
    float R01() { rng_ = rng_ * 1664525u + 1013904223u; return float(rng_ >> 8) / 16777216.0f; }
    bool RandSpot(float& x, float& z, float r);
    void Land(const V3& p);
    const MapSF* map_ = nullptr;
    const WeaponSystem* wp_ = nullptr;
    std::vector<Pick> picks_;
    std::vector<Flare> fl_;
    Crate crate_;
    bool has_ = false;
    float nextDrop_ = 0;
    uint32_t rng_ = 13572468u;
    struct Smoke { V3 p; float l, L, vx, vz; };
    std::vector<Smoke> smoke_;
};
