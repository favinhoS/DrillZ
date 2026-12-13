// Aplica uma HR::Pose a um Character (player e policiais): dobra do tronco e mão no ferimento / sobre a cabeça.
#pragma once
#include "character.hpp"
#include "hit_react.hpp"

struct ReactBones {
    int sp0 = -1, sp1 = -1, sp2 = -1, head = -1;
    int lArm = -1, lFore = -1, lHand = -1, rArm = -1, rFore = -1, rHand = -1;
};

namespace RC {

inline V3 RotYv(const V3& v, float a) { float c = std::cos(a), s = std::sin(a); return {v.x * c + v.z * s, v.y, -v.x * s + v.z * c}; }

// 1) tronco e pescoço (antes dos braços)
inline void Bend(Character& ch, const ReactBones& b, const HR::Pose& p, float psi, float yaw) {
    if (std::fabs(p.pitch) + std::fabs(p.roll) + std::fabs(p.twist) + std::fabs(p.headPitch) + std::fabs(p.headRoll) < 1e-4f) return;
    ch.ReactBend(b.sp0, b.sp1, b.sp2, b.head, p.pitch, p.roll, p.twist, p.headPitch, p.headRoll, psi, yaw);
}

// 2) mãos livres vão ao ferimento (ou sobre a cabeça, na explosão). useL/useR: a mão não está ocupada segurando a arma.
// sp = posição do peito no mundo (depois da dobra); sc = escala do personagem. Devolve true se mexeu em alguma mão.
inline bool Hands(Character& ch, const ReactBones& b, const HR::Pose& p, const V3& sp, const V3& pos, float yaw, float psi, float sc, bool useL, bool useR, float wMul = 1.f) {
    bool moved = false;
    // só uma mão livre: ela alcança também o ferimento do outro lado (cruzando o corpo)
    float gL = p.grabL, gR = p.grabR;
    V3 wL = p.woundL, wR = p.woundR;
    if (useL && !useR && gR > gL) { gL = gR; wL = {-wR.x, wR.y, wR.z}; }
    if (useR && !useL && gL > gR) { gR = gL; wR = {-wL.x, wL.y, wL.z}; }
    auto one = [&](bool left, float grab, const V3& wound) {
        const int arm = left ? b.lArm : b.rArm, fore = left ? b.lFore : b.rFore, hand = left ? b.lHand : b.rHand;
        if (arm < 0 || fore < 0 || hand < 0) return;
        float g = std::max(grab * wMul, p.armsUp * wMul);
        if (g < 0.02f) return;
        const float s = left ? -1.f : 1.f;
        V3 off = p.armsUp > grab ? V3{s * 0.13f, 0.52f, -0.14f} : wound;  // mãos sobre a cabeça
        V3 tgt = RotYv(off, psi);
        tgt = {sp.x + tgt.x, sp.y + tgt.y, sp.z + tgt.z};
        V3 cur = ch.NodeWorldPos(hand, pos, yaw, sc);
        V3 t{cur.x + (tgt.x - cur.x) * std::min(1.f, g), cur.y + (tgt.y - cur.y) * std::min(1.f, g), cur.z + (tgt.z - cur.z) * std::min(1.f, g)};
        V3 pole = RotYv({s * 0.6f, -0.8f, 0.4f}, psi);  // cotovelo para fora e para baixo
        ch.ReachWorld(arm, fore, hand, t, pole, pos, yaw, sc);
        moved = true;
    };
    if (useL) one(true, gL, wL);
    if (useR) one(false, gR, wR);
    return moved;
}

}  // namespace RC
