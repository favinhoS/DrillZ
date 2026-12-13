// Reações a tiro/explosão no estilo "Euphoria" (GTA V com ERO / RAGEuphoria, RDR2, Max Payne 3), sem física de verdade:
// um pequeno simulador de molas + máquina de estados que produz, a cada quadro, uma POSE de reação
// (dobra do tronco, estalo do pescoço, mão no ferimento, joelhos, cambaleio) que o Player, os policiais e os zumbis aplicam
// por cima da animação normal. Puro cálculo, sem raylib.
//
// O que foi inspirado nos pacotes ERO 1.9.4 / RAGEuphoria 1.5 (parâmetros do behaviours.xml):
//   * shot.grabHoldTime (ERO 10 s, RAGE 2 s) + timeBeforeReachForWound 0,05 s  -> a mão vai ao ferimento e fica lá
//   * shotSnap (snap da coluna e do pescoço na direção da bala)                 -> flinch por mola, amplitude pela direção do tiro
//   * shotShockSpin (5..10)                                                     -> giro de choque no peito
//   * shotFallToKnees (ftkBalanceTime 1,2 s, ftkReachForWound, lunge 0,5)       -> "chance de cair de joelhos ao morrer"
//   * shotInGuts (coluna dobrada para frente), headshot = queda quase instantânea (com chance de contorcer)
//   * ERO 1.9.3: vivo balanceia 1 s e volta à animação; "last stand": armado atira enquanto balança
//   * upperBodyFlinch / braceForImpact: explosão -> mãos sobre a cabeça
// Convenções (espaço do corpo, como no resto do jogo): x = direita, y = cima, frente = -z. pitch > 0 dobra para a frente,
// roll > 0 inclina para a direita.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

#include "math3d.hpp"

namespace HR {

enum Zone { kHead = 0, kNeck, kChest, kGut, kArm, kLeg, kNumZones };
enum Phase { kAlive = 0, kDying, kKnees, kFallen };

struct Tune {
    float holdTime = 5.0f;        // quanto tempo a mão fica no ferimento depois do último tiro (ERO: 10 s, RAGE: 2 s)
    float reachDelay = 0.05f;     // timeBeforeReachForWound
    float balanceAlive = 1.0f;    // ERO 1.9.3: vivo cambaleia ~1 s
    float kneesChance = 0.35f;    // chance de cair de joelhos ao morrer (não vale para tiro na cabeça)
    float kneesTime = 0.9f;       // quanto tempo fica de joelhos (ftkBalanceTime 1,2 s)
    float lastStandChance = 0.5f; // armados atiram enquanto caem
    float headInstantChance = 0.75f;  // tiro na cabeça: derruba na hora (senão ainda agarra o ferimento um instante)
    float strength = 1.0f;        // 1 = padrão; <1 reage menos (tank), >1 mais
};

struct Pose {
    float pitch = 0, roll = 0, twist = 0;   // tronco (rad)
    float headPitch = 0, headRoll = 0;      // pescoço/cabeça (rad)
    float grabL = 0, grabR = 0;             // 0..1: quanto a mão esquerda/direita está no ferimento
    V3 woundL{}, woundR{};                  // alvo das mãos relativo ao peito (spine2), espaço do corpo
    float armsUp = 0;                       // 0..1: mãos sobre a cabeça (explosão)
    float kneel = 0;                        // 0..1: de joelhos
    float stumble = 0;                      // 0..1: peso do cambaleio (pernas dando passos)
    V3 vel{};                               // velocidade do cambaleio no mundo (m/s, só x/z)
    float lastStand = 0;                    // 1 enquanto o armado "morrendo" pode atirar
    float twitch = 0;                       // 0..1 contorção das pernas (tiro na cabeça, no chão)
    Phase phase = kAlive;
    float fallT = 0;                        // segundos desde que começou a cair (tempo do clip de morte)
    int zone = -1;
};

struct HitIn {
    float dx = 0, dz = 0;      // direção em que a bala viaja (mundo; não precisa ser unitária)
    float yaw = 0;             // giro do corpo (0 olha para -Z)
    float h01 = 0.6f;          // altura do impacto: 0 = pés, 1 = topo da cabeça
    float lat = 0;             // deslocamento lateral do impacto em relação ao centro, + = direita do corpo (m)
    float dmg = 1;             // dano (1 = tiro de AK)
    bool lethal = false;       // este tiro mata
    bool armed = false;        // tem arma na mão (pode fazer "last stand")
    bool moving = false;       // estava andando/correndo
};

class State {
public:
    Tune tune;

    void Reset() {
        const Tune t = tune;
        *this = State();
        tune = t;
    }
    void Seed(uint32_t s) { rng_ = s * 2654435761u + 12345u; }

    bool Dying() const { return pose_.phase == kDying || pose_.phase == kKnees; }
    bool Fallen() const { return pose_.phase == kFallen; }
    bool Active() const { return pose_.phase != kAlive || holdT_ > 0 || Moving(); }
    const Pose& pose() const { return pose_; }
    float flinch() const { return std::fabs(pitch_.x) + std::fabs(roll_.x) + std::fabs(hp_.x) + std::fabs(hr_.x); }

    // ---------------------------------------------------------------- eventos
    void Hit(const HitIn& h) {
        if (pose_.phase == kFallen) return;
        float dl = std::sqrt(h.dx * h.dx + h.dz * h.dz);
        float dx = dl > 1e-5f ? h.dx / dl : 0, dz = dl > 1e-5f ? h.dz / dl : -1;
        const float fx = -std::sin(h.yaw), fz = -std::cos(h.yaw), rx = std::cos(h.yaw), rz = -std::sin(h.yaw);
        const float cf = dx * fx + dz * fz, cr = dx * rx + dz * rz;  // cf > 0: a bala vai no sentido da frente (veio de trás)
        const Zone z = ZoneOf(h);
        const float side = h.lat >= 0 ? 1.f : -1.f;
        float amp = std::min(1.2f, std::max(0.5f, 0.5f + 0.25f * h.dmg)) * tune.strength;

        // estalo: o tronco é jogado na direção da bala; pescoço acompanha com mais força
        pitch_.v += cf * 4.3f * amp;
        roll_.v += cr * 3.2f * amp;
        const float hz = (z == kHead || z == kNeck) ? 1.8f : 1.0f;
        hp_.v += cf * 6.0f * amp * hz;
        hr_.v += cr * 4.5f * amp * hz + (R() - 0.5f) * 1.5f * hz;
        if (z == kChest) twist_.v += (R() < 0.5f ? -1.f : 1.f) * (1.2f + 1.6f * R()) * amp;  // giro de choque
        if (z == kGut) pitch_.v += 2.2f * amp;                                                // dobra com a dor

        // agarrar o ferimento
        zone_ = z;
        side_ = side;
        pose_.zone = z;
        holdT_ = tune.holdTime;
        holdMax_ = tune.holdTime;
        reachT_ = tune.reachDelay;
        SetBias(z, side);
        // cambaleio na direção do tiro (o ERO tirou a "força de Hollywood": aqui é moderado)
        float sp = (0.9f + 1.1f * amp) * (z == kLeg ? 0.6f : 1.f) * (h.moving ? 1.2f : 1.f);
        stumbleDur_ = std::max(stumbleDur_, tune.balanceAlive);
        stumbleT_ = 0;
        stumbleV_ = {dx * sp, 0, dz * sp};

        if (h.lethal && pose_.phase == kAlive) BeginDeath(z, h);
        else if (h.lethal && Dying()) dyingT_ = dyingDur_;  // rematou: cai já
        else if (pose_.phase == kDying && z == kHead) dyingT_ = std::max(dyingT_, dyingDur_ * 0.8f);
    }

    // explosão: tenta cobrir a cabeça com as mãos e é jogado para longe (dx,dz = de onde vem a onda de choque para fora)
    void Explosion(float dx, float dz, float yaw, float strength01, bool lethal) {
        if (pose_.phase == kFallen) return;
        float dl = std::sqrt(dx * dx + dz * dz);
        if (dl > 1e-5f) { dx /= dl; dz /= dl; } else { dx = 0; dz = -1; }
        const float fx = -std::sin(yaw), fz = -std::cos(yaw);
        const float k = std::min(1.f, std::max(0.2f, strength01));
        pitch_.v += 3.0f * k;  // encolhe
        pitch_.v += (dx * fx + dz * fz) * 2.5f * k;
        armsT_ = 1.2f;
        stumbleDur_ = 0.9f; stumbleT_ = 0;
        stumbleV_ = {dx * 3.2f * k, 0, dz * 3.2f * k};
        zone_ = kHead;
        pose_.zone = kHead;
        if (lethal && pose_.phase == kAlive) {
            pose_.phase = kDying; dyingT_ = 0; dyingDur_ = 0.45f + 0.3f * R(); willKneel_ = false; lastStandDur_ = 0;
        }
    }

    // ---------------------------------------------------------------- passo
    void Update(float dt) {
        dt = std::min(0.1f, std::max(0.0001f, dt));
        // tempo do ferimento
        if (reachT_ > 0) reachT_ -= dt;
        const bool dying = Dying();
        if (holdT_ > 0 && !dying) holdT_ -= dt;
        const bool holding = (holdT_ > 0 || dying || pose_.phase == kFallen) && reachT_ <= 0;
        if (holdT_ <= 0 && !dying && pose_.phase != kFallen) bias_ = {0, 0, 0, 0};

        // molas: o tronco vai para a "dobra" do ferimento enquanto a mão segura, senão volta ao zero
        const float f = dying ? 1.f : (holdT_ > 0 ? 1.f : 0.f);
        Spring(pitch_, bias_.p * f, 48.f, 6.3f, dt);
        Spring(roll_, bias_.r * f, 48.f, 6.3f, dt);
        Spring(hp_, bias_.hp * f, 70.f, 7.5f, dt);
        Spring(hr_, bias_.hr * f, 70.f, 7.5f, dt);
        Spring(twist_, 0, 30.f, 5.f, dt);

        // alvos das mãos: sobem rápido e soltam devagar no fim do tempo
        float grab = 0;
        if (holding) grab = (dying || pose_.phase == kFallen) ? 1.f : std::min(1.f, holdT_ / 0.6f);
        Approach(grabAmt_, grab, grab > grabAmt_ ? 9.f * dt : 2.5f * dt);
        if (armsT_ > 0) armsT_ -= dt;
        Approach(armsAmt_, armsT_ > 0 ? 1.f : 0.f, (armsT_ > 0 ? 10.f : 2.f) * dt);

        // cambaleio
        stumbleT_ += dt;
        float sv = 0;
        if (stumbleT_ < stumbleDur_) {
            float u = 1.f - stumbleT_ / stumbleDur_;
            sv = u * u;
        }
        pose_.vel = {stumbleV_.x * sv, 0, stumbleV_.z * sv};
        pose_.stumble = std::min(1.f, sv * 1.6f);

        // morte em fases
        if (pose_.phase == kDying) {
            dyingT_ += dt;
            pose_.lastStand = (lastStandDur_ > 0 && dyingT_ < lastStandDur_) ? 1.f : 0.f;
            if (dyingT_ >= dyingDur_) {
                if (willKneel_) { pose_.phase = kKnees; kneelT_ = 0; stumbleDur_ = 0; pose_.lastStand = 0; }
                else Fall();
            }
        } else if (pose_.phase == kKnees) {
            kneelT_ += dt;
            if (kneelT_ >= kneelDur_) Fall();
        } else if (pose_.phase == kFallen) {
            pose_.fallT += dt;
        }
        Approach(kneelAmt_, pose_.phase == kKnees ? 1.f : 0.f, 5.f * dt);
        if (pose_.phase == kFallen && zone_ == kHead && twitchT_ > 0) twitchT_ -= dt;

        pose_.pitch = pitch_.x; pose_.roll = roll_.x; pose_.twist = twist_.x;
        pose_.headPitch = hp_.x; pose_.headRoll = hr_.x;
        pose_.grabL = grabAmt_ * handL_; pose_.grabR = grabAmt_ * handR_;
        pose_.woundL = woundL_; pose_.woundR = woundR_;
        pose_.armsUp = armsAmt_;
        pose_.kneel = kneelAmt_;
        pose_.twitch = (twitchT_ > 0 && pose_.phase == kFallen) ? std::min(1.f, twitchT_) : 0.f;
        if (pose_.phase != kDying) pose_.lastStand = 0;
    }

private:
    struct Sp { float x = 0, v = 0; };
    struct Bias { float p = 0, r = 0, hp = 0, hr = 0; };

    bool Moving() const { return std::fabs(pitch_.x) > 0.01f || std::fabs(roll_.x) > 0.01f || std::fabs(hp_.x) > 0.01f || grabAmt_ > 0.01f || armsAmt_ > 0.01f || stumbleT_ < stumbleDur_; }

    float R() { rng_ = rng_ * 1664525u + 1013904223u; return float(rng_ >> 8) / 16777216.0f; }
    static void Approach(float& x, float t, float k) { x += (t - x) * std::min(1.f, k); }
    static void Spring(Sp& s, float tgt, float k, float c, float dt) {
        s.v += (-k * (s.x - tgt) - c * s.v) * dt;
        s.x += s.v * dt;
        s.x = std::max(-1.1f, std::min(1.1f, s.x));
        if (s.x == 1.1f || s.x == -1.1f) s.v = 0;
    }

    Zone ZoneOf(const HitIn& h) const {
        if (h.h01 >= 0.84f) return kHead;
        if (h.h01 >= 0.76f) return kNeck;
        if (h.h01 < 0.38f) return kLeg;
        if (std::fabs(h.lat) > 0.26f) return kArm;
        return h.h01 >= 0.52f ? kChest : kGut;
    }

    // dobra do tronco enquanto segura + onde cada mão vai (relativo ao peito; frente = -z)
    void SetBias(Zone z, float s) {
        bias_ = {0, 0, 0, 0};
        handL_ = handR_ = 0;
        switch (z) {
            case kHead:
                bias_.hp = -0.15f; bias_.hr = s * 0.3f;
                (s > 0 ? handR_ : handL_) = 1;
                (s > 0 ? woundR_ : woundL_) = {s * 0.13f, 0.30f, -0.06f};
                break;
            case kNeck:
                bias_.hr = s * 0.35f; bias_.p = 0.08f;
                (s > 0 ? handR_ : handL_) = 1;
                (s > 0 ? woundR_ : woundL_) = {s * 0.07f, 0.20f, -0.10f};
                break;
            case kChest:
                bias_.p = 0.14f; bias_.hp = 0.1f;
                handR_ = handL_ = 1;
                woundR_ = {0.10f, -0.01f, -0.17f}; woundL_ = {-0.10f, -0.01f, -0.17f};
                break;
            case kGut:
                bias_.p = 0.50f; bias_.hp = 0.25f;  // coluna dobrada para frente
                handR_ = handL_ = 1;
                woundR_ = {0.09f, -0.29f, -0.17f}; woundL_ = {-0.09f, -0.29f, -0.17f};
                break;
            case kArm:  // a mão do lado oposto segura o braço ferido
                bias_.r = s * 0.12f; bias_.p = 0.1f;
                (s > 0 ? handL_ : handR_) = 1;
                (s > 0 ? woundL_ : woundR_) = {s * 0.27f, -0.03f, -0.06f};
                break;
            case kLeg:
                bias_.p = 0.38f; bias_.hp = 0.3f;
                handR_ = handL_ = 1;
                woundR_ = {0.12f, -0.62f, -0.24f}; woundL_ = {-0.12f, -0.62f, -0.24f};
                break;
            default: break;
        }
    }

    void BeginDeath(Zone z, const HitIn& h) {
        pose_.phase = kDying;
        dyingT_ = 0;
        willKneel_ = false;
        lastStandDur_ = 0;
        switch (z) {
            case kHead:
                dyingDur_ = R() < tune.headInstantChance ? 0.04f + 0.08f * R() : 0.45f + 0.3f * R();
                twitchT_ = 1.f + R();
                break;
            case kNeck: dyingDur_ = 0.9f + 0.5f * R(); break;  // "tentando estancar o sangue"
            case kChest: dyingDur_ = 0.55f + 0.45f * R(); break;
            case kGut: dyingDur_ = 0.8f + 0.5f * R(); break;
            case kArm: dyingDur_ = 0.35f + 0.3f * R(); break;
            case kLeg: dyingDur_ = 0.3f + 0.3f * R(); break;
            default: dyingDur_ = 0.5f; break;
        }
        if (z != kHead) {
            const float pk = tune.kneesChance + (z == kLeg ? 0.3f : 0.f);
            willKneel_ = R() < pk;
            kneelDur_ = tune.kneesTime * (0.6f + 0.8f * R());
            if (willKneel_) dyingDur_ = std::max(dyingDur_, 0.4f);
            if (h.armed && R() < tune.lastStandChance) lastStandDur_ = dyingDur_ * 0.85f + (willKneel_ ? kneelDur_ * 0.5f : 0.f);
        }
        stumbleDur_ = std::max(stumbleDur_, dyingDur_ + (willKneel_ ? 0.3f : 0.f));
    }

    void Fall() {
        pose_.phase = kFallen;
        pose_.fallT = 0;
        pose_.lastStand = 0;
        stumbleDur_ = 0;
    }

    Sp pitch_, roll_, twist_, hp_, hr_;
    Bias bias_;
    V3 woundL_{}, woundR_{};
    float handL_ = 0, handR_ = 0;
    float holdT_ = 0, holdMax_ = 0, reachT_ = 0, grabAmt_ = 0, armsT_ = 0, armsAmt_ = 0, kneelAmt_ = 0;
    float stumbleT_ = 99, stumbleDur_ = 0;
    V3 stumbleV_{};
    float dyingT_ = 0, dyingDur_ = 0, kneelT_ = 0, kneelDur_ = 0, lastStandDur_ = 0, twitchT_ = 0;
    bool willKneel_ = false;
    int zone_ = -1;
    float side_ = 1;
    uint32_t rng_ = 987654321u;
    Pose pose_;
};

}  // namespace HR
