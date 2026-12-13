// Player (CJ): movimento sobre o mapa + máquina de animação (porte de drv() do HTML original).
#pragma once
#include <string>
#include <vector>

#include "character.hpp"
#include "input.hpp"
#include "map_sf.hpp"
#include "hit_react.hpp"
#include "math3d.hpp"
#include "react_char.hpp"
#include "reload_anim.hpp"

// Valores do jogo original (spdNow, stepPl): corrida 6, sprint 9,5, mirando 3,6, agachado 3; pulo 6,2; gravidade 18.
// Estimado (não achei no JS): raio de colisão do player.
namespace PlayerCfg {
constexpr float kRunSpeed = 6.0f;
constexpr float kSprintSpeed = 9.5f;
constexpr float kAdsSpeed = 3.6f;
constexpr float kCrouchSpeed = 3.0f;
constexpr float kJumpVel = 6.2f;
constexpr float kGravity = 18.0f;
constexpr float kRadius = 0.4f;  // estimado
}  // namespace PlayerCfg

class Player {
public:
    bool Load(const std::string& playerDir);  // depois de InitWindow
    void Unload();
    void Spawn(const MapSF& map, float x, float z, float yaw);
    // aimFacing: com arma em punho mirando/atirando o corpo gira para onde a câmera olha (aimM do JS)
    void Update(float dt, const InputState& in, float camYaw, const MapSF& map, bool aimFacing = false);
    void Draw();

    // Dentro de um carro: o motorista fica sentado (clip Driving). Update normal não é chamado nesse estado.
    void EnterSeat();
    void UpdateSeated(float dt, const V3& seatPos, float carYaw);
    void LeaveSeat(const MapSF& map, float x, float z, float yawOut);
    bool seated() const { return seated_; }
    Character& character() { return ch_; }  // para vestir roupas (Character::Dress)
    V3 HandWorld() const;  // mão direita no mundo (onde a arma é segurada)
    V3 LeftHandWorld() const;
    // Pose do tronco e dos braços segurando a arma (porte de "tronco" + "braços seguram a arma" de drv() do JS).
    // A arma NÃO aponta mais direto para o ponto mirado: ela segue o corpo (yaw + torção limitada a ±1,3 rad),
    // como no JS. Assim os braços nunca vão parar nas costas quando a câmera olha para o outro lado.
    struct HoldPose {
        float dt = 0.016f;
        float camYaw = 0;       // para onde a câmera olha
        float look = 0;         // pitch da câmera (rad, + = olhando para cima)
        bool aimOn = false;     // mirando / atirando (aimM do JS): o tronco gira para a câmera e a arma sobe
        float reload = -1;      // progresso da recarga 0..1, -1 = nenhuma
        const RA::Spec* rspec = nullptr;  // coreografia da arma (RA::SpecFor); sem ela não há animação de recarga
        bool rEmpty = true;     // recarga com pente vazio (inclui armar a arma no fim)
        int rShells = 1;        // cartuchos que vão entrar (escopeta/sniper)
        float swing = -1;       // golpe corpo a corpo 0..1, -1 = nenhum
        bool melee = false;
    };
    void ApplyHold(const HoldPose& h);
    float holdYaw() const { return holdYaw_; }      // direção em que a arma aponta (psi do JS)
    float holdPitch() const { return holdPitch_; }  // inclinação da arma (sem o "bump" da recarga)
    // inclinação da arma durante a recarga (já aplicada à mão): somar à pitch e usar como roll ao montar a matriz da arma
    void ReloadPose(float& pitchAdd, float& roll) const { pitchAdd = rlPitch_; roll = rlRoll_; }
    bool magVisible() const { return rlProp_ != RA::kPropNone; }
    int reloadProp() const { return rlProp_; }       // RA::Prop: o que a mão esquerda está segurando
    bool gunMagHidden() const { return rlHide_; }    // o pente da arma está fora (não desenhar o pente do modelo)
    V3 magWorld() const { return magPos_; }          // onde desenhar o prop
    // ---- reação a tiro / morte (hit_react.hpp): tronco dobra, mão no ferimento, cambaleio, queda em fases ----
    // lethal = este tiro zera a vida (chame ANTES de marcar dead). A animação de morte só começa depois de "dying".
    void Hit(const HR::HitIn& h);
    void Explosion(float dx, float dz, float strength01, bool lethal) { react_.Explosion(dx, dz, yaw, strength01, lethal); }
    bool dying() const { return dead && react_.Dying(); }  // morreu, mas ainda está de pé balançando / de joelhos
    const HR::State& react() const { return react_; }
    void ApplyReactOnly();  // sem arma na mão (ou morrendo): aplica só a reação ao corpo; chame depois de Update e antes de Draw
    float stamina() const { return sta_; }
    bool sprinting() const { return spr_; }
    bool crouched() const { return crouching; }

    V3 pos;
    float yaw = 0;  // direção do corpo (0 = olha para -Z)
    bool crouching = false;
    bool dead = false;
    float speed() const { return sp_; }
    bool onGround() const { return onGround_; }
    float vy() const { return vy_; }  // velocidade vertical (a câmera usa para o "tranco" ao pousar)

private:
    Character ch_;
    // índices dos clips
    int rightHand_ = -1;
    int spine0_ = -1, spine1_ = -1, spine2_ = -1, head_ = -1, rArm_ = -1, rFore_ = -1, lArm_ = -1, lFore_ = -1, leftHand_ = -1;
    float tw_ = 0, aks_ = 0;              // torção do tronco e mira suavizada (st.tw / st.aks do JS)
    float holdYaw_ = 0, holdPitch_ = 0;
    bool back_ = false;                   // andando de costas (anima as pernas ao contrário)
    HR::State react_;
    ReactBones rb_;
    int rlProp_ = 0;
    bool rlHide_ = false;
    float rlPitch_ = 0, rlRoll_ = 0;
    V3 magPos_{};
    float sta_ = 100, sprLock_ = 0;
    bool spr_ = false;
    int cDriving_ = -1;
    bool seated_ = false;
    float drivingT_ = 0;
    int cIdle_ = -1, cWalk_ = -1, cRun_ = -1, cCrIdle_ = -1, cCrWalk_ = -1, cJump_ = -1, cDie_ = -1;
    std::vector<float> times_, weights_;

    float vx_ = 0, vz_ = 0, vy_ = 0;
    bool onGround_ = true, wasAir_ = false;
    float sp_ = 0, md_ = 0;  // velocidade medida; direção do movimento
    float cb_ = 0, jw_ = 0, dw_ = 0;
    float airT_ = 0, landT_ = 9, dieT_ = 0;
};
