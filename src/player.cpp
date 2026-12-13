#include "player.hpp"

#include <algorithm>
#include <cmath>

using namespace PlayerCfg;

bool Player::Load(const std::string& playerDir) {
    if (!ch_.Load(playerDir)) return false;
    cIdle_ = ch_.ClipIndex("Idle");
    cWalk_ = ch_.ClipIndex("Walking");
    cRun_ = ch_.ClipIndex("Running");
    cCrIdle_ = ch_.ClipIndex("Crouch_Idle");
    cCrWalk_ = ch_.ClipIndex("Crouched_W");
    cJump_ = ch_.ClipIndex("Jump");
    cDie_ = ch_.ClipIndex("Die");
    cDriving_ = ch_.ClipIndex("Driving");
    rightHand_ = ch_.NodeByName("RightHand");
    leftHand_ = ch_.NodeByName("LeftHand");
    spine0_ = ch_.NodeByName("Spine");
    spine1_ = ch_.NodeByName("Spine1");
    spine2_ = ch_.NodeByName("Spine2");
    head_ = ch_.NodeByName("Head");
    rArm_ = ch_.NodeByName("RightArm");
    rFore_ = ch_.NodeByName("RightForeArm");
    lArm_ = ch_.NodeByName("LeftArm");
    lFore_ = ch_.NodeByName("LeftForeArm");
    rb_ = {spine0_, spine1_, spine2_, head_, lArm_, lFore_, leftHand_, rArm_, rFore_, rightHand_};
    if (cIdle_ < 0 || cWalk_ < 0 || cRun_ < 0 || cCrIdle_ < 0 || cCrWalk_ < 0 || cJump_ < 0 || cDie_ < 0) {
        TraceLog(LOG_ERROR, "Player: faltam clips de animacao em %s", playerDir.c_str());
        return false;
    }
    times_.assign(ch_.ClipCount(), 0.f);
    weights_.assign(ch_.ClipCount(), 0.f);
    return true;
}

void Player::Unload() { ch_.Unload(); }

void Player::Spawn(const MapSF& map, float x, float z, float yawIn) {
    pos = {x, map.HeightAt(x, z), z};
    yaw = yawIn;
    vx_ = vz_ = vy_ = 0;
    onGround_ = true;
    wasAir_ = false;
    sp_ = 0;
    airT_ = 0;
    landT_ = 9;
    dieT_ = 0;
    cb_ = jw_ = dw_ = 0;
    crouching = dead = false;
    seated_ = false;
    sta_ = 100;
    sprLock_ = 0;
    spr_ = false;
    tw_ = aks_ = 0;
    back_ = false;
    react_.Reset();
}

static float Wrap(float t, float dur) {
    if (dur <= 0) return 0;
    t = std::fmod(t, dur);
    return t < 0 ? t + dur : t;
}

void Player::Update(float dt, const InputState& in, float camYaw, const MapSF& map, bool aimFacing) {
    dt = std::min(0.1f, std::max(0.0001f, dt));

    if (in.deadToggle) dead = !dead;
    if (in.crouchToggle && !dead) crouching = !crouching;
    if (!dead && react_.Fallen()) react_.Reset();  // reviveu
    react_.Update(dt);
    const bool vdead = dead && !react_.Dying();    // a animação de morte só entra quando termina o balanço / o joelho

    // ---------- movimento (relativo à câmera: frente = (-sin, -cos)) ----------
    const float fx = -std::sin(camYaw), fz = -std::cos(camYaw);
    const float rx = std::cos(camYaw), rz = -std::sin(camYaw);
    float wx = fx * in.moveY + rx * in.moveX, wz = fz * in.moveY + rz * in.moveX;
    float mag = std::min(1.0f, std::sqrt(wx * wx + wz * wz));
    // velocidade (spdNow do JS): agachado 3, mirando 3,6, sprint 9,5 (gasta fôlego), senão 6
    bool want = in.sprintHeld && mag > 0.1f && !crouching && !in.adsHeld && !in.fireHeld && sta_ > 0 && sprLock_ <= 0 && !dead;
    spr_ = want;
    if (spr_) {
        sta_ = std::max(0.f, sta_ - 22.f * dt);
        if (sta_ <= 0) sprLock_ = 1;
    } else {
        sta_ = std::min(100.f, sta_ + (mag > 0.1f ? 12.f : 22.f) * dt);
    }
    if (sprLock_ > 0 && sta_ >= 30.f) sprLock_ = 0;
    float maxSp = crouching ? kCrouchSpeed : (in.adsHeld ? kAdsSpeed : (spr_ ? kSprintSpeed : kRunSpeed));
    float tx = 0, tz = 0;
    if (mag > 1e-4f && !dead) {
        float len = std::sqrt(wx * wx + wz * wz);
        tx = wx / len * maxSp * mag;
        tz = wz / len * maxSp * mag;
    }
    const HR::Pose& rp = react_.pose();
    if (dead && react_.Dying()) { tx = rp.vel.x; tz = rp.vel.z; }  // morrendo: só o cambaleio move o corpo
    else if (!dead) { tx += rp.vel.x * 0.35f; tz += rp.vel.z * 0.35f; }  // vivo: um empurrãozinho, sem tirar o controle
    float k = std::min(1.0f, dt * 12.0f);
    vx_ += (tx - vx_) * k;
    vz_ += (tz - vz_) * k;

    float ox = pos.x, oz = pos.z;
    float nx = ox + vx_ * dt, nz = oz + vz_ * dt;
    map.PushOut(nx, nz, kRadius);
    map.ClampToBounds(nx, nz);

    // medido depois da colisão (andar contra a parede vira "parado", como no JS)
    float dx = nx - ox, dz = nz - oz, d0 = std::sqrt(dx * dx + dz * dz);
    float v = (d0 < 3.0f) ? d0 / dt : 0.f;
    if (v > 0.8f) md_ = std::atan2(-dx, -dz);
    sp_ += (v - sp_) * std::min(1.0f, dt * 10.0f);
    pos.x = nx;
    pos.z = nz;

    // ---------- vertical ----------
    float gy = map.HeightAt(pos.x, pos.z);
    if (in.jump && onGround_ && !dead) {
        vy_ = kJumpVel;
        onGround_ = false;
    }
    if (!onGround_) {
        vy_ -= kGravity * dt;
        pos.y += vy_ * dt;
        if (pos.y <= gy) {
            pos.y = gy;
            vy_ = 0;
            onGround_ = true;
        }
    } else if (pos.y - gy > 0.3f) {  // chão sumiu embaixo: cai
        onGround_ = false;
        vy_ = 0;
    } else {
        pos.y = gy;
    }

    // ---------- direção do corpo (drv() do JS) ----------
    // mirando: corpo para onde a câmera olha (andando de lado, vira 60% para o lado do movimento);
    // sem mirar: anda de frente para onde se move; parado, fica como está.
    if (!dead) {  // (morto não gira)
        float ty = yaw;
        if (aimFacing) {
            if (sp_ > 1.0f) {
                float rel = AngDiff(camYaw, md_);
                ty = std::fabs(rel) < 1.9f ? camYaw + rel * 0.6f : camYaw;
            } else {
                ty = camYaw;
            }
        } else if (sp_ > 1.0f) {
            ty = md_;
        }
        yaw += AngDiff(yaw, ty) * std::min(1.0f, dt * (aimFacing ? 14.0f : 9.0f));
    }
    if (sp_ > 1.0f) {  // de costas em relação ao movimento (ex.: mirando e recuando): anima as pernas ao contrário
        float ph = std::fabs(AngDiff(yaw, md_));
        if (ph > 2.0f) back_ = true;
        else if (ph < 1.7f) back_ = false;
    }
    const float dir = back_ ? -1.f : 1.f;

    // ---------- pesos das animações (mesmas fórmulas do JS) ----------
    const float u = sp_;
    cb_ += ((crouching || rp.kneel > 0.5f ? 1.f : 0.f) - cb_) * std::min(1.0f, dt * 9.0f);
    bool air = !onGround_ && !vdead;
    if (air && !wasAir_) airT_ = 0;
    if (air) airT_ += dt;
    else {
        if (wasAir_) landT_ = 0;
        landT_ += dt;
    }
    wasAir_ = air;
    float jtT = (air || landT_ < 0.22f) ? 1.f : 0.f;
    jw_ += (jtT - jw_) * std::min(1.0f, dt * (jtT > 0 ? 14.0f : 9.0f));
    float jumpTime = air ? std::min(airT_, 0.62f) : std::min(0.62f + landT_, 0.86f);
    if (vdead) dieT_ += dt;
    else dieT_ = 0;
    dw_ += ((vdead ? 1.f : 0.f) - dw_) * std::min(1.0f, dt * 8.0f);
    float dieTime = std::min(dieT_, 2.6f);

    float wi = 1 - SmoothStep(0.2f, 1.f, u);
    float wr = SmoothStep(3.2f, 5.f, u);
    float ww = SmoothStep(0.2f, 1.f, u) * (1 - wr);
    float cw = SmoothStep(0.2f, 1.2f, u);
    float gw = (1 - jw_) * (1 - dw_);

    std::fill(weights_.begin(), weights_.end(), 0.f);
    weights_[cIdle_] = wi * (1 - cb_) * gw;
    weights_[cWalk_] = ww * (1 - cb_) * gw;
    weights_[cRun_] = wr * (1 - cb_) * gw;
    weights_[cCrIdle_] = (1 - cw) * cb_ * gw;
    weights_[cCrWalk_] = cw * cb_ * gw;
    weights_[cJump_] = jw_ * (1 - dw_);
    weights_[cDie_] = dw_;
    float tot = 0;
    for (float w : weights_) tot += w;
    if (tot < 1e-4f) { weights_[cIdle_] = 1; tot = 1; }
    for (float& w : weights_) w /= tot;

    // ---------- tempos ----------
    auto adv = [&](int c, float scale) { times_[c] = Wrap(times_[c] + dt * scale, ch_.ClipDuration(c)); };
    adv(cIdle_, 1.f);
    adv(cCrIdle_, 1.f);
    adv(cWalk_, dir * std::min(1.9f, std::max(0.6f, 0.55f + u * 0.4f)));
    adv(cRun_, dir * std::min(2.2f, std::max(0.9f, 0.85f + 0.14f * u)));
    adv(cCrWalk_, dir * std::min(1.6f, std::max(0.6f, 0.5f + u * 0.45f)));
    times_[cJump_] = std::min(jumpTime, ch_.ClipDuration(cJump_));
    times_[cDie_] = std::min(dieTime, ch_.ClipDuration(cDie_));

    ch_.SetPose(weights_, times_, jw_, dw_);
}

V3 Player::LeftHandWorld() const { return ch_.NodeWorldPos(leftHand_, pos, yaw, seated_ ? 0.88f : 1.0f); }

static V3 RotY3(const V3& v, float a) {  // rotação em Y (mesma convenção do JS: -Z é a frente em a = 0)
    float c = std::cos(a), s = std::sin(a);
    return {v.x * c + v.z * s, v.y, -v.x * s + v.z * c};
}
static V3 Add3(const V3& a, const V3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static V3 Lerp3(const V3& a, const V3& b, float t) { return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t}; }
static float Lerp1(float a, float b, float t) { return a + (b - a) * t; }

void Player::ApplyHold(const HoldPose& h) {
    rlProp_ = RA::kPropNone;
    rlHide_ = false;
    rlPitch_ = rlRoll_ = 0;
    if (seated_ || dead || spine2_ < 0 || rArm_ < 0 || rFore_ < 0 || rightHand_ < 0) return;
    const float dt = std::min(0.1f, std::max(0.0001f, h.dt));
    const float sc = 1.0f;

    // aks_ = mira suavizada (st.aks do JS). Mirando/atirando o tronco gira para a câmera, no máximo 1,3 rad em
    // relação ao corpo (st.tw); sem mirar, a torção volta a 0 e os braços ficam na frente do corpo.
    aks_ += ((h.aimOn ? 1.f : 0.f) - aks_) * std::min(1.0f, dt * 10.0f);
    const float ak = aks_;
    const float twT = h.aimOn ? std::max(-1.3f, std::min(1.3f, AngDiff(yaw, h.camYaw))) : 0.f;
    tw_ += (twT - tw_) * std::min(1.0f, dt * 14.0f);
    const float psi = yaw + tw_;  // direção do tronco = direção da arma
    const float look = std::max(-1.2f, std::min(1.2f, h.look));
    ch_.TwistTorso(spine0_, spine1_, spine2_, head_, tw_, look * (0.5f + 0.5f * ak), psi, yaw);
    RC::Bend(ch_, rb_, react_.pose(), psi, yaw);  // levou tiro: o tronco e o pescoço estalam (antes dos braços)

    // inclinação da arma: sobe com a mira da câmera; abaixada (-0,55 rad) quando não está mirando; corpo a corpo -0,3 + golpe
    float gpBase = h.look * ak - 0.55f * (1 - ak);
    if (h.melee) gpBase = -0.3f - (h.swing >= 0 ? std::sin(h.swing * kPi) * 1.3f : 0.f);
    // coreografia da recarga (mão esquerda, balanço da arma, props); sem recarga o quadro padrão = apoio no guarda-mão
    RA::Frame rf;
    const bool reloading = h.reload >= 0 && h.rspec && !h.melee;
    if (reloading) rf = RA::Eval(*h.rspec, h.reload, h.rEmpty, h.rShells);
    const float gpx = rf.pitch, roll = rf.roll;
    rlPitch_ = gpx;
    rlRoll_ = roll;
    const float gp = gpBase + gpx;
    holdYaw_ = psi;
    holdPitch_ = gpBase;
    const V3 Sp = ch_.NodeWorldPos(spine2_, pos, yaw, sc);  // depois da torção do tronco

    // rotação da arma: Ry(psi) * Rx(gp) * Rz(roll)  (THREE.Euler 'YXZ')
    M4 RG = M4Mul(M4RotY(psi), M4Mul(M4RotX(gp), M4RotZ(roll)));
    auto G = [&](const V3& o) { return M4Dir(RG, o); };

    float rx = Lerp1(0.14f, 0.09f, ak), ry = Lerp1(-0.2f, -0.03f, ak), rz = Lerp1(-0.2f, -0.25f, ak);
    if (h.melee) {
        rx = 0.2f; ry = -0.3f; rz = -0.25f;
        if (h.swing >= 0) {
            if (h.swing < 0.3f) {
                float a = h.swing / 0.3f;
                rx = Lerp1(0.2f, 0.3f, a); ry = Lerp1(-0.3f, 0.22f, a); rz = Lerp1(-0.25f, -0.1f, a);
            } else {
                float b = SmoothStep(0, 1, (h.swing - 0.3f) / 0.7f);
                rx = Lerp1(0.3f, -0.2f, b); ry = Lerp1(0.22f, -0.4f, b); rz = Lerp1(-0.1f, -0.55f, b);
            }
        }
    }
    V3 Rw = Add3(Sp, RotY3({rx, ry, rz}, psi));
    if (reloading) Rw = Add3(Rw, G(rf.kick));  // a arma (e a mão direita) dá o solavanco do encaixe / do ferrolho
    V3 Gp = h.melee ? Rw : Add3(Rw, G({0, 0.08f, -0.06f}));
    V3 poleR = RotY3({0.5f, -1, 0.35f}, psi), poleL = RotY3({-0.5f, -1, 0.35f}, psi);
    ch_.ReachWorld(rArm_, rFore_, rightHand_, Rw, poleR, pos, yaw, sc);

    if (!h.melee && lArm_ >= 0 && lFore_ >= 0 && leftHand_ >= 0) {
        const float zf = -0.221f;  // clamp(mz * .34, -.26, -.1) com mz = -.65
        auto lg = [&](float x, float y, float z) { return Add3(Gp, G({x, y, z})); };
        V3 Lw = lg(0, -0.045f, zf);
        if (reloading) {
            const V3 Bu = Add3(Sp, RotY3({-0.2f, -0.34f, -0.08f}, psi));  // cinto / colete (espaço do corpo)
            V3 gp3 = lg(rf.g.x, rf.g.y, rf.g.z);
            Lw = Lerp3(gp3, Bu, rf.belt);
            if (rf.prop != RA::kPropNone) {
                rlProp_ = rf.prop;
                const V3 d = G({0, -0.03f, 0});  // o pente fica na palma, um pouco abaixo do pulso
                magPos_ = Add3(Lw, d);
            }
            rlHide_ = rf.hideMag;
        }
        ch_.ReachWorld(lArm_, lFore_, leftHand_, Lw, poleL, pos, yaw, sc);
        // mão esquerda livre (não está mirando nem recarregando) vai ao ferimento / sobre a cabeça
        if (!reloading) RC::Hands(ch_, rb_, react_.pose(), Sp, pos, yaw, psi, sc, true, false, 1.f - ak);
    }
    ch_.RefreshSkin();
}

void Player::Hit(const HR::HitIn& h) {
    if (seated_) return;
    HR::HitIn k = h;
    k.yaw = yaw;
    k.moving = sp_ > 1.0f;
    react_.Hit(k);
}

void Player::ApplyReactOnly() {
    if (seated_ || spine2_ < 0 || (dead && !react_.Dying())) return;
    const HR::Pose& p = react_.pose();
    if (!react_.Active()) return;
    RC::Bend(ch_, rb_, p, yaw, yaw);
    const V3 Sp = ch_.NodeWorldPos(spine2_, pos, yaw, 1.0f);
    RC::Hands(ch_, rb_, p, Sp, pos, yaw, yaw, 1.0f, true, true, 1.f);
    ch_.RefreshSkin();
}

V3 Player::HandWorld() const { return ch_.NodeWorldPos(rightHand_, pos, yaw, seated_ ? 0.88f : 1.0f); }

void Player::Draw() { ch_.Draw(pos, yaw, seated_ ? 0.88f : 1.0f); }  // 0.88 = escala do motorista no JS

void Player::EnterSeat() {
    seated_ = true;
    vx_ = vz_ = vy_ = 0;
    sp_ = 0;
    crouching = false;
    drivingT_ = 0;
}

void Player::UpdateSeated(float dt, const V3& seatPos, float carYaw) {
    pos = seatPos;
    yaw = carYaw;
    std::fill(weights_.begin(), weights_.end(), 0.f);
    if (cDriving_ >= 0) {
        weights_[cDriving_] = 1.f;
        drivingT_ = Wrap(drivingT_ + dt, ch_.ClipDuration(cDriving_));
        times_[cDriving_] = drivingT_;
    } else {
        weights_[cIdle_] = 1.f;
    }
    ch_.SetPose(weights_, times_, 0.f, 0.f);
}

void Player::LeaveSeat(const MapSF& map, float x, float z, float yawOut) {
    seated_ = false;
    pos = {x, map.HeightAt(x, z), z};
    yaw = yawOut;
    vx_ = vz_ = vy_ = 0;
    onGround_ = true;
    wasAir_ = false;
    sp_ = 0;
    landT_ = 9;
    cb_ = jw_ = dw_ = 0;
    tw_ = aks_ = 0;
    back_ = false;
}
