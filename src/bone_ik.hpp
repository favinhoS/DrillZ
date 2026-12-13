// FK/IK mínimo sobre arrays de ossos (pai, T local, Q local), para os zumbis (cujo esqueleto não é um Character).
// Tudo no espaço do esqueleto (Valve Biped, Z para cima). Mesma matemática de Character::AimBone / ReachWorld.
#pragma once
#include <vector>

#include "hit_react.hpp"
#include "math3d.hpp"

namespace BIK {

inline Q4 QMul(const Q4& a, const Q4& b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
inline Q4 QInv(const Q4& q) { return {-q.x, -q.y, -q.z, q.w}; }
inline Q4 QAxisAngle(const V3& a, float ang) {
    float l = std::sqrt(Dot(a, a));
    if (l < 1e-9f) return {0, 0, 0, 1};
    float s = std::sin(ang / 2) / l;
    return {a.x * s, a.y * s, a.z * s, std::cos(ang / 2)};
}
inline Q4 QFromUnit(const V3& a, const V3& b) {  // menor rotação que leva a em b (unitários)
    float d = Dot(a, b);
    if (d < -0.999999f) {
        V3 ax = std::fabs(a.x) < 0.9f ? V3{1, 0, 0} : V3{0, 1, 0};
        V3 c = Cross(a, ax);
        return QAxisAngle(c, kPi);
    }
    V3 c = Cross(a, b);
    return QNormalize({c.x, c.y, c.z, 1 + d});
}
inline Q4 QFromM4(const M4& m) {  // rotação pura (colunas ortonormalizadas)
    auto nrm = [](V3 v) { float l = std::sqrt(Dot(v, v)); return l > 1e-12f ? V3{v.x / l, v.y / l, v.z / l} : V3{1, 0, 0}; };
    V3 c0 = nrm({m.m[0], m.m[1], m.m[2]}), c1 = nrm({m.m[4], m.m[5], m.m[6]}), c2 = nrm({m.m[8], m.m[9], m.m[10]});
    float tr = c0.x + c1.y + c2.z;
    Q4 q;
    if (tr > 0) { float s = std::sqrt(tr + 1) * 2; q = {(c1.z - c2.y) / s, (c2.x - c0.z) / s, (c0.y - c1.x) / s, s / 4}; }
    else if (c0.x > c1.y && c0.x > c2.z) { float s = std::sqrt(1 + c0.x - c1.y - c2.z) * 2; q = {s / 4, (c1.x + c0.y) / s, (c2.x + c0.z) / s, (c1.z - c2.y) / s}; }
    else if (c1.y > c2.z) { float s = std::sqrt(1 + c1.y - c0.x - c2.z) * 2; q = {(c1.x + c0.y) / s, s / 4, (c2.y + c1.z) / s, (c2.x - c0.z) / s}; }
    else { float s = std::sqrt(1 + c2.z - c0.x - c1.y) * 2; q = {(c2.x + c0.z) / s, (c2.y + c1.z) / s, s / 4, (c0.y - c1.x) / s}; }
    return QNormalize(q);
}

inline void World(const std::vector<int>& par, const std::vector<V3>& T, const std::vector<Q4>& Q, std::vector<M4>& W) {
    W.resize(T.size());
    for (size_t i = 0; i < T.size(); i++) {
        M4 l = M4FromTRS(T[i], QNormalize(Q[i]), {1, 1, 1});
        W[i] = (par[i] >= 0) ? M4Mul(W[par[i]], l) : l;
    }
}
inline V3 Pos(const std::vector<M4>& W, int i) { return {W[i].m[12], W[i].m[13], W[i].m[14]}; }

// gira o osso (em torno do pivô dele) por uma rotação dada no espaço do esqueleto; recalcula o mundo
inline void RotateWorld(const std::vector<int>& par, const std::vector<V3>& T, std::vector<Q4>& Q, std::vector<M4>& W, int bone, const Q4& q) {
    int p = par[bone];
    Q4 qp = p >= 0 ? QFromM4(W[p]) : Q4{0, 0, 0, 1};
    Q[bone] = QNormalize(QMul(QMul(QMul(QInv(qp), q), qp), Q[bone]));
    World(par, T, Q, W);
}

inline void Aim(const std::vector<int>& par, const std::vector<V3>& T, std::vector<Q4>& Q, std::vector<M4>& W, int bone, int child, const V3& to) {
    V3 p0 = Pos(W, bone), p1 = Pos(W, child);
    V3 v1{p1.x - p0.x, p1.y - p0.y, p1.z - p0.z}, v2{to.x - p0.x, to.y - p0.y, to.z - p0.z};
    float l1 = std::sqrt(Dot(v1, v1)), l2 = std::sqrt(Dot(v2, v2));
    if (l1 < 1e-9f || l2 < 1e-9f) return;
    RotateWorld(par, T, Q, W, bone, QFromUnit({v1.x / l1, v1.y / l1, v1.z / l1}, {v2.x / l2, v2.y / l2, v2.z / l2}));
}

// IK de dois ossos (braço): leva a mão a `target` com o cotovelo para o lado de `pole`
inline void Reach(const std::vector<int>& par, const std::vector<V3>& T, std::vector<Q4>& Q, std::vector<M4>& W, int up, int fo, int ha, const V3& target, const V3& pole) {
    V3 pS = Pos(W, up), pE = Pos(W, fo), pH = Pos(W, ha);
    auto sub = [](V3 a, V3 b) { return V3{a.x - b.x, a.y - b.y, a.z - b.z}; };
    auto len = [](V3 a) { return std::sqrt(Dot(a, a)); };
    float l1 = len(sub(pE, pS)), l2 = len(sub(pH, pE));
    V3 dd = sub(target, pS);
    float dist = std::min(std::max(len(dd), std::fabs(l1 - l2) + 1e-3f * (l1 + l2)), (l1 + l2) * 0.995f);
    float dl = len(dd);
    if (dl < 1e-9f) return;
    dd = {dd.x / dl, dd.y / dl, dd.z / dl};
    float a = (l1 * l1 - l2 * l2 + dist * dist) / (2 * dist), hh = std::sqrt(std::max(0.f, l1 * l1 - a * a));
    float pd = Dot(pole, dd);
    V3 pv{pole.x - dd.x * pd, pole.y - dd.y * pd, pole.z - dd.z * pd};
    float pl = len(pv);
    if (pl < 1e-6f) pv = {0, 0, -1}; else pv = {pv.x / pl, pv.y / pl, pv.z / pl};
    V3 el{pS.x + dd.x * a + pv.x * hh, pS.y + dd.y * a + pv.y * hh, pS.z + dd.z * a + pv.z * hh};
    V3 tg{pS.x + dd.x * dist, pS.y + dd.y * dist, pS.z + dd.z * dist};
    Aim(par, T, Q, W, up, fo, el);
    Aim(par, T, Q, W, fo, ha, tg);
}

// ---- reação a tiro no esqueleto dos zumbis ----
struct ZBones {
    int sp[3] = {-1, -1, -1}, neck = -1, head = -1;
    int lUp = -1, lFo = -1, lHa = -1, rUp = -1, rFo = -1, rHa = -1;
    bool ok() const { return sp[0] >= 0 && sp[1] >= 0 && sp[2] >= 0 && head >= 0 && lUp >= 0 && lFo >= 0 && lHa >= 0 && rUp >= 0 && rFo >= 0 && rHa >= 0; }
};

// Esqueleto: direita = -x, frente = -y, cima = +z; 66 unidades por metro.
constexpr float kUnitsPerM = 66.f;
inline V3 BodyToSkel(const V3& b) { return {-b.x * kUnitsPerM, b.z * kUnitsPerM, b.y * kUnitsPerM}; }

inline void ApplyPose(const std::vector<int>& par, const std::vector<V3>& T, std::vector<Q4>& Q, const ZBones& zb, const HR::Pose& p, float armW) {
    std::vector<M4> W;
    World(par, T, Q, W);
    const V3 Rx{-1, 0, 0}, Fw{0, -1, 0}, Up{0, 0, 1};
    const float ws[3] = {0.30f, 0.35f, 0.35f};
    for (int i = 0; i < 3; i++) {
        Q4 q = QMul(QAxisAngle(Fw, p.roll * ws[i]), QAxisAngle(Rx, -p.pitch * ws[i]));
        RotateWorld(par, T, Q, W, zb.sp[i], QMul(QAxisAngle(Up, p.twist * ws[i]), q));
    }
    if (zb.neck >= 0) RotateWorld(par, T, Q, W, zb.neck, QMul(QAxisAngle(Fw, p.headRoll * 0.4f), QAxisAngle(Rx, -p.headPitch * 0.4f)));
    RotateWorld(par, T, Q, W, zb.head, QMul(QAxisAngle(Fw, p.headRoll * 0.6f), QAxisAngle(Rx, -p.headPitch * 0.6f)));
    if (armW <= 0.01f) return;
    const V3 chest = Pos(W, zb.sp[2]);
    auto hand = [&](bool left, float grab, const V3& wound) {
        float g = std::max(grab, p.armsUp) * armW;
        if (g < 0.02f) return;
        const int up = left ? zb.lUp : zb.rUp, fo = left ? zb.lFo : zb.rFo, ha = left ? zb.lHa : zb.rHa;
        const float s = left ? -1.f : 1.f;  // corpo: direita +x
        V3 off = p.armsUp > grab ? V3{s * 0.13f, 0.52f, -0.14f} : wound;
        V3 o = BodyToSkel(off);
        V3 tgt{chest.x + o.x, chest.y + o.y, chest.z + o.z};
        V3 cur = Pos(W, ha);
        V3 t{cur.x + (tgt.x - cur.x) * std::min(1.f, g), cur.y + (tgt.y - cur.y) * std::min(1.f, g), cur.z + (tgt.z - cur.z) * std::min(1.f, g)};
        V3 pole{left ? 0.6f : -0.6f, 0.4f, -0.8f};  // cotovelo para fora, para trás e para baixo
        Reach(par, T, Q, W, up, fo, ha, t, pole);
    };
    float gL = p.grabL, gR = p.grabR;
    V3 wL = p.woundL, wR = p.woundR;
    hand(true, gL, wL);
    hand(false, gR, wR);
}

}  // namespace BIK
