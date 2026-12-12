// Armas do Drill Z (porte de WP/AM, shoot/shoot1/stepFx e dos modelos procedurais mkG do HTML original).
// A tabela e os modelos vêm de src/weapon_data.inc (gerado por tools/gen_weapons.py a partir do JS).
#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "map_sf.hpp"
#include "math3d.hpp"
#include "raylib.h"
#include "reload_anim.hpp"
#include "vehicle.hpp"
#include "weapon_data.inc"

struct WeaponState {
    int def = 0;  // índice em kWeapons
    int cur = 0;  // balas no pente
    int res = 0;  // reserva
};

struct Bullet {
    V3 pos, vel;
    float age = 0, dmg = 1;
};

struct Spark {
    V3 pos, vel;
    float life = 0;
    int kind = 0;  // 0 poeira, 1 faísca, 2 sangue
};

// Objetos soltos no mundo: pente jogado fora, cápsulas, cartuchos. Caem, quicam uma ou duas vezes e somem.
struct Debris {
    V3 pos, vel, ang, angVel, size;
    int kind = 0;  // 0 pente, 1 cápsula (latão), 2 cartucho de escopeta
    float life = 0, maxLife = 0;
    bool rest = false;
};

enum HitKind { kHitNone = 0, kHitBox = 1, kHitGround = 2, kHitEnemy = 3, kHitCar = 4 };

// Chamada pelas balas a cada passo: true se acertou um inimigo (marco 5 liga isto aos zumbis/policiais).
using EnemyHitFn = std::function<bool(const V3& p, const V3& dir, float dmg)>;
// Golpe corpo a corpo: origem, direção frontal, alcance, dano.
using MeleeFn = std::function<void(const V3& origin, const V3& fwd, float range, float dmg)>;

struct FireResult {
    bool fired = false;
    bool melee = false;
    float kickPitch = 0, kickYaw = 0;  // recuo a aplicar na câmera (rad); pitch > 0 = mira sobe
};

class WeaponSystem {
public:
    static constexpr float kBulletSpeed = 110.0f;
    static constexpr float kHeldScale = RA::kHeldScale;  // wpModel(): escala 2,1 no espaço do esqueleto x escala do CJ

    bool Init();  // cria as malhas (depois de InitWindow)
    void Unload();
    void Reset();                        // inventário inicial: só a AK-47, pente cheio
    bool Give(const std::string& key);   // true se era nova; se já tem, completa a munição
    void GiveAll();                      // teste: todas as armas
    int Count() const { return (int)slots_.size(); }
    int CurrentSlot() const { return cur_; }
    const WeaponState& State() const { return slots_[cur_]; }
    const WeaponDef& Def() const { return kWeapons[slots_[cur_].def]; }
    const WeaponState& StateAt(int i) const { return slots_[i]; }
    const WeaponDef& DefAt(int i) const { return kWeapons[slots_[i].def]; }

    // loja / airdrop / chão
    bool Has(const std::string& key) const;
    int IndexOf(const std::string& key) const;  // índice em kWeapons, -1 se não existe
    WeaponState& StateMut(int i) { return slots_[i]; }
    int SlotOf(const std::string& key) const;   // slot na mochila, -1 se não tem
    bool Buy(const std::string& key);           // nova arma com 3 pentes e já na mão (gAddW do JS); false se já tinha
    void DrawModel(int defIndex, const M4& model) const;  // modelo de qualquer arma (itens no chão, inimigos)
    float dmgMul = 1.0f;                        // 'pu.perm' do JS: dano +10% por compra (máx. 1,3)

    void Select(int slot);
    void Next() { Select((cur_ + 1) % Count()); }
    void Prev() { Select((cur_ + Count() - 1) % Count()); }
    void StartReload();
    void AddKillAmmo();  // matar um zumbi devolve munição à arma atual (applyKill do JS)
    float ReloadLeft() const { return rl_; }
    // progresso da recarga 0..1 (-1 = não está recarregando). A duração muda: recarga tática é mais curta que com
    // pente vazio, e escopeta/sniper dependem de quantos cartuchos faltam.
    float ReloadProgress() const { return rl_ > 0 && rlTotal_ > 0 ? std::fmax(0.f, std::fmin(1.f, 1.f - rl_ / rlTotal_)) : -1.f; }
    bool ReloadEmpty() const { return rlEmpty_; }   // a recarga começou com o pente vazio (arma precisa ser armada)
    int ReloadShells() const { return rlShells_; }  // cartuchos que vão entrar nesta recarga
    const RA::Spec& CurSpec() const { return RA::SpecFor(Def().key); }
    // Posições vivas usadas pelos eventos (pente solto, cápsula): chame todo quadro antes de Fire/Update.
    void SetAnchors(const M4& held, const V3& leftHand) { held_ = held; leftHand_ = leftHand; anchors_ = true; }
    std::function<void(int evt)> onReloadEvent;  // RA::kEv*: para tocar sons
    int debrisCount() const { return (int)debris_.size(); }
    const std::vector<Debris>& debris() const { return debris_; }
    float SinceShot() const { return sinceShot_; }

    // Atira (ou golpeia). muzzle = ponta do cano no mundo; aim = ponto que a mira cobre; ads 0..1; crouch.
    // Respeita cadência, recarga e munição. Devolve o recuo para a câmera.
    FireResult Fire(const V3& muzzle, const V3& aim, float ads, bool crouch);

    void Update(float dt, const MapSF& map, const CarSystem* cars, const EnemyHitFn& enemyHit);

    // Desenho dentro do BeginMode3D
    void DrawWorld() const;                                              // balas, partículas, clarão
    void DrawHeld(const M4& model, bool hideMag = false) const;          // arma atual na mão (já com escala); hideMag = pente fora
    void DrawReloadProp(int prop, const V3& pos, const M4& held) const;  // pente/cartucho na mão esquerda durante a recarga
    M4 HeldMatrix(const V3& handPos, float yaw, float pitch, float roll = 0.0f) const;      // matriz da arma na mão
    V3 MuzzleWorld(const M4& heldModel) const;                           // ponta do cano

    // Ponto que a mira (centro da tela) cobre: marcha o raio até terreno/caixa/carro.
    static V3 AimPoint(const V3& camPos, const V3& camDir, float minDist, const MapSF& map, const CarSystem* cars);

    MeleeFn onMelee;
    std::string message;  // aviso curto ("Sem munição!")
    float messageT = 0;
    int lastHit = kHitNone;  // para o marcador de acerto
    float hitMarkT = 0;
    int bulletCount() const { return (int)bullets_.size(); }
    float flashT() const { return flashT_; }

private:
    float Rand01() {
        rng_ = rng_ * 1664525u + 1013904223u;
        return float(rng_ >> 8) / 16777216.0f;
    }
    void Burst(const V3& p, int kind);
    void BuildMeshes();
    void SpawnDebris(int kind, const V3& p, const V3& v, const V3& size, float life);
    void OnReloadEvents(int ev, int nShells);
    void EjectCasing();

    std::vector<WeaponState> slots_;
    int cur_ = 0;
    float cool_ = 0, rl_ = 0, sinceShot_ = 99, flashT_ = 0, autoReloadT_ = 0, noAmmoT_ = 0;
    uint32_t rng_ = 12345u;
    std::vector<Bullet> bullets_;
    std::vector<Spark> sparks_;
    Mesh meshes_[16]{};
    Mesh meshesNoMag_[16]{};         // mesmo modelo sem o pente (enquanto o pente está fora)
    Mesh unit_[3]{};                 // cubo unitário: pente (preto), latão, cartucho vermelho
    float rlTotal_ = 0;
    bool rlEmpty_ = false;
    int rlShells_ = 1;
    M4 held_ = M4Identity();
    V3 leftHand_{};
    bool anchors_ = false;
    std::vector<Debris> debris_;
    Material mat_{};
    V3 lastMuzzle_{};
    V3 lastDir_{0, 0, -1};
    bool loaded_ = false;
};
