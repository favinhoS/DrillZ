// Euphoria dos policiais: ragdoll ATIVO em tempo real (inspirado no motor NaturalMotion usado em GTA IV/V, RDR e Max Payne 3,
// e nos ajustes dos mods RAGEuphoria 1.5 e E.R.O 1.9.4: equilibrar depois do tiro, agarrar o ferimento, ajoelhar, "último tiro",
// atropelamento sem rolar por cima do carro, tentar se segurar na queda).
//
// Como funciona: 16 pontos (pélvis, coluna, peito, cabeça, ombros, cotovelos, mãos, quadris, joelhos, pés) com restrições de
// distância (PBD) + "músculos" (molas que puxam cada ponto para a pose em pé) + controlador de equilíbrio (apoio da pélvis,
// passos de recuperação pelo ponto de captura). A reação muda conforme a causa (tiro/corpo a corpo/carro/queda/explosão) e a região
// do corpo. Os músculos enfraquecem até o corpo ficar mole (ragdoll puro). Só os policiais (EnemySystem) usam isto.
#pragma once
#include <cstdint>

#include "map_sf.hpp"
#include "math3d.hpp"
#include "peoplenav.hpp"

namespace euph {

enum Part { PELVIS, SPINE, CHEST, HEAD, L_SH, R_SH, L_ELB, R_ELB, L_HAND, R_HAND, L_HIP, R_HIP, L_KNEE, R_KNEE, L_FOOT, R_FOOT, NP };

enum class Cause { Shot, Melee, Car, Fall, Blast };
enum class Region { Head, Chest, Gut, LegL, LegR, ArmL, ArmR, Body };

struct Hit {
    Cause cause = Cause::Shot;
    Region region = Region::Chest;
    V3 pos{}, dir{0, 0, -1};  // ponto do impacto e direção em que o projétil/carro/golpe se move
    float severity = .3f;     // 0..1 (dano / vida máxima)
    float speed = 0;          // m/s (carro, queda)
    bool lethal = false;
    bool armed = true;        // pode usar o "último tiro" e soltar a arma
};

// Pose em pé medida no esqueleto (chame uma vez no Load, com a pose parada, posição 0 e yaw 0).
void Calibrate(const V3 world[NP], float footRadius);
bool Calibrated();
float PelvisRestHeight();

class Rag {
public:
    bool on = false;
    bool dead = false;       // a reação foi letal: nunca volta a levantar
    bool gunHeld = true;     // false depois que soltou a arma
    V3 gunP{}, gunV{};       // arma no chão
    float gunYaw = 0;
    V3 aimDir{0, 0, -1};     // direção do último tiro (mira do "último tiro"); o chamador atualiza a cada quadro
    V3 p[NP], v[NP];         // posição e velocidade dos pontos (espaço do mundo)

    // Liga o ragdoll na posição dos pés (feet = x,z,y do chão), virado para `yaw` (convenção do jogo), com a velocidade do policial.
    void Start(const V3& feet, float yaw, const V3& vel, bool crouch, const MapSF& map);
    void React(const Hit& h);
    void Step(float dt, const MapSF& map, const PeopleNav* nav);

    float Blend() const;       // 1 = ragdoll, 0 = animação normal
    bool Finished() const { return finished_; }  // vivo e já recuperou: pode voltar para a IA
    float DrawYaw() const { return drawYaw_; }
    float TakeLanding() { float l = landV_; landV_ = 0; return l; }
    bool LastStand() const { return lastT_ > 0; }
    bool Settled() const { return settled_; }
    bool Lying() const;        // corpo no chão (pélvis baixa)
    void Nudge(int part, const V3& dv) { v[part].x += dv.x; v[part].y += dv.y; v[part].z += dv.z; settled_ = false; }
    void WakeUp() { settled_ = false; }

private:
    struct Foot { bool planted = true; V3 plant{}, from{}, to{}; float t = 0; };
    void Sub(float h, const MapSF& map);
    void Frame(float h);
    void BeginCollapse();
    void Kick(int part, const V3& dv);
    float Rand() { rng_ = rng_ * 1664525u + 1013904223u; return float(rng_ >> 8) / 16777216.0f; }

    // enquadramento do corpo
    V3 right_{1, 0, 0}, up_{0, 1, 0}, fwd_{0, 0, -1};
    float psi_ = 0, drawYaw_ = 0, tilt_ = 1;
    // músculos / controle
    float act_ = 1, actTarget_ = 1, actRate_ = 1, actLeg_ = 1, legTarget_ = 1;
    float legStr_[2] = {1, 1};
    float holdT_ = 0, lieT_ = 0, t_ = 0, lastHit_ = 0, stepCd_ = 0;
    float standH_ = 1, hunch_ = 0, grab_ = 0, brace_ = 0, cover_ = 0, shock_ = 0, twitch_ = 0, twitchCd_ = 0, lastT_ = 0;
    int wound_ = -1, woundHand_ = L_HAND;
    bool collapsed_ = false, knock_ = false, kneel_ = false, crouch_ = false, recovering_ = false, finished_ = false, settled_ = false;
    bool grabOnLie_ = false, bothHands_ = false, lying_ = false;
    float acc_ = 0;
    float recT_ = 0, blendIn_ = 0, calmT_ = 0, still_ = 0, airT_ = 0, landV_ = 0, maxT_ = 0, kneelT_ = 0, recDur_ = .7f;
    V3 lean_{};
    Foot foot_[2];
    bool contact_[NP] = {};
    uint32_t rng_ = 987654321u;
};

}  // namespace euph
