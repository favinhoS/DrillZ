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

    // ---------- direção do corpo ----------
    if (!dead && aimFacing) yaw += AngDiff(yaw, camYaw) * std::min(1.0f, dt * 9.0f);  // mirando: corpo para onde a câmera olha
    else if (!dead && sp_ > 1.0f) yaw += AngDiff(yaw, md_) * std::min(1.0f, dt * 9.0f);

    // ---------- pesos das animações (mesmas fórmulas do JS) ----------
    const float u = sp_;
    cb_ += ((crouching ? 1.f : 0.f) - cb_) * std::min(1.0f, dt * 9.0f);
    bool air = !onGround_ && !dead;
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
    if (dead) dieT_ += dt;
    else dieT_ = 0;
    dw_ += ((dead ? 1.f : 0.f) - dw_) * std::min(1.0f, dt * 8.0f);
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
    adv(cWalk_, std::min(1.9f, std::max(0.6f, 0.55f + u * 0.4f)));
    adv(cRun_, std::min(2.2f, std::max(0.9f, 0.85f + 0.14f * u)));
    adv(cCrWalk_, std::min(1.6f, std::max(0.6f, 0.5f + u * 0.45f)));
    times_[cJump_] = std::min(jumpTime, ch_.ClipDuration(cJump_));
    times_[cDie_] = std::min(dieTime, ch_.ClipDuration(cDie_));

    ch_.SetPose(weights_, times_, jw_, dw_);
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
}
