// Matemática 3D mínima, no mesmo formato do three.js/glTF (matriz coluna-principal),
// para o skinning ficar idêntico ao do HTML original sem depender da convenção do raymath.
#pragma once
#include <algorithm>
#include <cmath>

struct V3 {
    float x = 0, y = 0, z = 0;
};
struct Q4 {
    float x = 0, y = 0, z = 0, w = 1;
};
struct M4 {
    float m[16];  // m[coluna*4 + linha]
};

constexpr float kPi = 3.14159265358979f;

inline M4 M4Identity() {
    M4 r;
    for (int i = 0; i < 16; i++) r.m[i] = (i % 5 == 0) ? 1.f : 0.f;
    return r;
}

// a * b (aplica b primeiro, depois a)
inline M4 M4Mul(const M4& a, const M4& b) {
    M4 o;
    for (int c = 0; c < 4; c++)
        for (int r = 0; r < 4; r++) {
            float s = 0;
            for (int k = 0; k < 4; k++) s += a.m[k * 4 + r] * b.m[c * 4 + k];
            o.m[c * 4 + r] = s;
        }
    return o;
}

inline M4 M4FromTRS(const V3& t, const Q4& q, const V3& s) {
    float x = q.x, y = q.y, z = q.z, w = q.w;
    M4 r = M4Identity();
    r.m[0] = (1 - 2 * (y * y + z * z)) * s.x;
    r.m[1] = (2 * (x * y + z * w)) * s.x;
    r.m[2] = (2 * (x * z - y * w)) * s.x;
    r.m[4] = (2 * (x * y - z * w)) * s.y;
    r.m[5] = (1 - 2 * (x * x + z * z)) * s.y;
    r.m[6] = (2 * (y * z + x * w)) * s.y;
    r.m[8] = (2 * (x * z + y * w)) * s.z;
    r.m[9] = (2 * (y * z - x * w)) * s.z;
    r.m[10] = (1 - 2 * (x * x + y * y)) * s.z;
    r.m[12] = t.x;
    r.m[13] = t.y;
    r.m[14] = t.z;
    return r;
}

inline V3 M4Point(const M4& a, const V3& p) {
    return {a.m[0] * p.x + a.m[4] * p.y + a.m[8] * p.z + a.m[12], a.m[1] * p.x + a.m[5] * p.y + a.m[9] * p.z + a.m[13],
            a.m[2] * p.x + a.m[6] * p.y + a.m[10] * p.z + a.m[14]};
}

inline V3 M4Dir(const M4& a, const V3& p) {
    return {a.m[0] * p.x + a.m[4] * p.y + a.m[8] * p.z, a.m[1] * p.x + a.m[5] * p.y + a.m[9] * p.z,
            a.m[2] * p.x + a.m[6] * p.y + a.m[10] * p.z};
}

inline V3 Cross(const V3& a, const V3& b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float Dot(const V3& a, const V3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

// Inversa de uma matriz afim (rotação*escala + translação).
inline M4 M4AffineInverse(const M4& a) {
    V3 c0{a.m[0], a.m[1], a.m[2]}, c1{a.m[4], a.m[5], a.m[6]}, c2{a.m[8], a.m[9], a.m[10]};
    V3 r0 = Cross(c1, c2), r1 = Cross(c2, c0), r2 = Cross(c0, c1);
    float det = Dot(c0, r0);
    float id = (std::fabs(det) > 1e-20f) ? 1.0f / det : 0.0f;
    M4 o = M4Identity();
    o.m[0] = r0.x * id; o.m[4] = r0.y * id; o.m[8] = r0.z * id;
    o.m[1] = r1.x * id; o.m[5] = r1.y * id; o.m[9] = r1.z * id;
    o.m[2] = r2.x * id; o.m[6] = r2.y * id; o.m[10] = r2.z * id;
    V3 t{a.m[12], a.m[13], a.m[14]};
    V3 ti = M4Dir(o, t);
    o.m[12] = -ti.x; o.m[13] = -ti.y; o.m[14] = -ti.z;
    return o;
}

inline Q4 QNormalize(Q4 q) {
    float l = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    if (l < 1e-12f) return Q4{0, 0, 0, 1};
    return {q.x / l, q.y / l, q.z / l, q.w / l};
}

inline float QDot(const Q4& a, const Q4& b) { return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w; }

inline Q4 QSlerp(Q4 a, Q4 b, float t) {
    float d = QDot(a, b);
    if (d < 0) { b = {-b.x, -b.y, -b.z, -b.w}; d = -d; }
    if (d > 0.9995f) {
        return QNormalize({a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t});
    }
    float th = std::acos(d), s = std::sin(th);
    float wa = std::sin((1 - t) * th) / s, wb = std::sin(t * th) / s;
    return {a.x * wa + b.x * wb, a.y * wa + b.y * wb, a.z * wa + b.z * wb, a.w * wa + b.w * wb};
}

inline float SmoothStep(float a, float b, float x) {
    float t = std::min(1.0f, std::max(0.0f, (x - a) / (b - a)));
    return t * t * (3 - 2 * t);
}

// menor diferença angular b - a, em [-pi, pi]
inline float AngDiff(float a, float b) {
    float d = std::fmod(b - a, 2 * kPi);
    if (d > kPi) d -= 2 * kPi;
    if (d < -kPi) d += 2 * kPi;
    return d;
}

// ---- transformações básicas (mesma convenção do three.js: rotação positiva = anti-horário olhando contra o eixo) ----
inline M4 M4Translate(const V3& t) {
    M4 r = M4Identity();
    r.m[12] = t.x; r.m[13] = t.y; r.m[14] = t.z;
    return r;
}
inline M4 M4RotX(float a) {
    float c = std::cos(a), s = std::sin(a);
    M4 r = M4Identity();
    r.m[5] = c; r.m[9] = -s; r.m[6] = s; r.m[10] = c;
    return r;
}
inline M4 M4RotY(float a) {
    float c = std::cos(a), s = std::sin(a);
    M4 r = M4Identity();
    r.m[0] = c; r.m[8] = s; r.m[2] = -s; r.m[10] = c;
    return r;
}
inline M4 M4RotZ(float a) {
    float c = std::cos(a), s = std::sin(a);
    M4 r = M4Identity();
    r.m[0] = c; r.m[4] = -s; r.m[1] = s; r.m[5] = c;
    return r;
}
