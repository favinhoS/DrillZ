#include "euphoria.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace euph {
namespace {

inline V3 Ad(const V3& a, const V3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 Sb(const V3& a, const V3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 Ml(const V3& a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float Ln(const V3& a) { return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); }
inline V3 Nm(const V3& a) { float l = Ln(a); return l < 1e-6f ? V3{0, 0, 0} : Ml(a, 1.f / l); }
inline float Cl(float x, float a, float b) { return std::max(a, std::min(b, x)); }
inline float Lp(float a, float b, float t) { return a + (b - a) * t; }
inline V3 LpV(const V3& a, const V3& b, float t) { return {Lp(a.x, b.x, t), Lp(a.y, b.y, t), Lp(a.z, b.z, t)}; }

struct Con { int a, b; float lo, hi, k; };

struct Cal {
    bool ok = false;
    V3 loc[NP];            // posição em relação à pélvis, no enquadramento (direita, cima, frente) da pose medida
    float pelvisH = 1, footR = .08f, yaw0 = 0;
    std::vector<Con> cons;
    float inv[NP], rad[NP];
};
Cal g;

constexpr float kG = 9.81f;
constexpr float kStep = 1.f / 120.f;

const float kMass[NP] = {14, 9, 12, 5, 3.5f, 3.5f, 2, 2, 1.2f, 1.2f, 6, 6, 5, 5, 3, 3};
const float kRad[NP] = {.16f, .15f, .16f, .14f, .08f, .08f, .07f, .07f, .07f, .07f, .10f, .10f, .09f, .09f, .08f, .08f};

// quanto cada ponto acompanha a curvatura do tronco (encurvar / inclinar)
const float kHunchW[NP] = {0, .35f, .85f, 1.f, .8f, .8f, .5f, .5f, .4f, .4f, 0, 0, 0, 0, 0, 0};
const float kMuscle[NP] = {0, .9f, 1.f, .7f, .8f, .8f, .5f, .5f, .6f, .6f, 1.f, 1.f, .5f, .5f, 0, 0};

int Near(const V3 p[NP], const V3& at) {
    int best = CHEST; float bd = 1e9f;
    for (int i = 0; i < NP; i++) {
        if (i == L_SH || i == R_SH || i == L_HIP || i == R_HIP) continue;
        V3 d = Sb(p[i], at); float dd = d.x * d.x + d.y * d.y + d.z * d.z;
        if (dd < bd) { bd = dd; best = i; }
    }
    return best;
}
}  // namespace

bool Calibrated() { return g.ok; }
float PelvisRestHeight() { return g.pelvisH; }

void Calibrate(const V3 w[NP], float footRadius) {
    V3 r0 = Sb(w[R_HIP], w[L_HIP]); r0.y = 0; r0 = Nm(r0);
    if (Ln(r0) < .5f) return;
    g.yaw0 = std::atan2(-r0.z, r0.x);
    const V3 up{0, 1, 0};
    const V3 f0 = Cross(up, r0);
    for (int i = 0; i < NP; i++) {
        V3 rel = Sb(w[i], w[PELVIS]);
        g.loc[i] = {Dot(rel, r0), rel.y, Dot(rel, f0)};
        g.inv[i] = 1.f / kMass[i];
        g.rad[i] = kRad[i];
    }
    g.pelvisH = w[PELVIS].y;
    g.footR = Cl(std::min(footRadius, std::min(w[L_FOOT].y, w[R_FOOT].y)), .05f, .12f);
    g.rad[L_FOOT] = g.rad[R_FOOT] = g.footR;
    auto D = [&](int a, int b) { return Ln(Sb(w[a], w[b])); };
    g.cons.clear();
    auto ex = [&](int a, int b, float k = 1.f) { float d = D(a, b); g.cons.push_back({a, b, d, d, k}); };
    auto rg = [&](int a, int b, float lo, float hi, float k) { float d = D(a, b); g.cons.push_back({a, b, d * lo, d * hi, k}); };
    ex(PELVIS, SPINE); ex(SPINE, CHEST); ex(CHEST, HEAD);
    rg(PELVIS, CHEST, .78f, 1.f, 1.f); rg(SPINE, HEAD, .8f, 1.f, .8f);
    ex(CHEST, L_SH); ex(CHEST, R_SH); ex(SPINE, L_SH); ex(SPINE, R_SH); ex(L_SH, R_SH);
    ex(PELVIS, L_HIP); ex(PELVIS, R_HIP); ex(SPINE, L_HIP); ex(SPINE, R_HIP); ex(L_HIP, R_HIP);
    rg(L_SH, R_HIP, .9f, 1.06f, .5f); rg(R_SH, L_HIP, .9f, 1.06f, .5f);
    rg(HEAD, L_SH, .85f, 1.12f, .6f); rg(HEAD, R_SH, .85f, 1.12f, .6f);
    ex(L_SH, L_ELB); ex(L_ELB, L_HAND); ex(R_SH, R_ELB); ex(R_ELB, R_HAND);
    ex(L_HIP, L_KNEE); ex(L_KNEE, L_FOOT); ex(R_HIP, R_KNEE); ex(R_KNEE, R_FOOT);
    float la = D(L_SH, L_ELB) + D(L_ELB, L_HAND), ll = D(L_HIP, L_KNEE) + D(L_KNEE, L_FOOT);
    g.cons.push_back({L_SH, L_HAND, .12f * la, la, 1.f}); g.cons.push_back({R_SH, R_HAND, .12f * la, la, 1.f});
    g.cons.push_back({L_HIP, L_FOOT, .14f * ll, ll, 1.f}); g.cons.push_back({R_HIP, R_FOOT, .14f * ll, ll, 1.f});
    g.cons.push_back({L_KNEE, R_KNEE, .15f, 9.f, .8f}); g.cons.push_back({L_FOOT, R_FOOT, .13f, 9.f, .8f});
    g.cons.push_back({L_HAND, R_HAND, .08f, 9.f, .5f});
    g.ok = true;
}

// ------------------------------------------------------------------ início ------------------------------------------------------------------
void Rag::Start(const V3& feet, float yaw, const V3& vel, bool crouch, const MapSF& map) {
    if (!g.ok) return;
    on = true; dead = false; gunHeld = true; gunV = {0, 0, 0};
    crouch_ = crouch;
    psi_ = yaw + g.yaw0; drawYaw_ = yaw;
    const V3 R{std::cos(psi_), 0, -std::sin(psi_)}, F{-std::sin(psi_), 0, -std::cos(psi_)};
    const float gy = feet.y, k = crouch ? .72f : 1.f;
    for (int i = 0; i < NP; i++) {
        float y = (g.loc[i].y + g.pelvisH);
        if (i != L_FOOT && i != R_FOOT) y *= k;
        V3 q{feet.x + R.x * g.loc[i].x + F.x * g.loc[i].z, gy + y, feet.z + R.z * g.loc[i].x + F.z * g.loc[i].z};
        if (crouch && (i == L_KNEE || i == R_KNEE)) { q.x += F.x * .2f; q.z += F.z * .2f; }
        p[i] = q; v[i] = vel;
    }
    for (int f = 0; f < 2; f++) { foot_[f].planted = true; foot_[f].plant = p[f ? R_FOOT : L_FOOT]; foot_[f].t = 0; }
    act_ = actTarget_ = actLeg_ = legTarget_ = 1; actRate_ = 3; legStr_[0] = legStr_[1] = 1;
    holdT_ = lieT_ = t_ = stepCd_ = 0; lastHit_ = 0; hunch_ = grab_ = brace_ = cover_ = shock_ = twitch_ = twitchCd_ = lastT_ = 0;
    wound_ = -1; woundHand_ = L_HAND; bothHands_ = false;
    collapsed_ = knock_ = kneel_ = recovering_ = finished_ = settled_ = grabOnLie_ = lying_ = false;
    recT_ = blendIn_ = calmT_ = still_ = airT_ = landV_ = kneelT_ = 0; maxT_ = 2.2f; recDur_ = .35f;
    lean_ = {0, 0, 0};
    standH_ = g.pelvisH * k;
    rng_ ^= (uint32_t)(feet.x * 1000) * 2654435761u ^ (uint32_t)(feet.z * 1000);
    Frame(0);
}

bool Rag::Lying() const { return lying_; }

float Rag::Blend() const {
    float b = std::min(1.f, blendIn_);
    if (recovering_) { float u = Cl(recT_ / recDur_, 0.f, 1.f); b *= 1.f - u * u * (3 - 2 * u); }
    return b;
}

void Rag::Kick(int part, const V3& dv) { v[part] = Ad(v[part], dv); settled_ = false; }

// ------------------------------------------------------------------ reação ------------------------------------------------------------------
void Rag::React(const Hit& h) {
    if (!on) return;
    settled_ = false; lastHit_ = 0; recovering_ = false; recT_ = 0; finished_ = false;
    V3 dh = Nm({h.dir.x, h.dir.y * .15f, h.dir.z});
    if (Ln(dh) < .1f) dh = fwd_;
    const V3 up{0, 1, 0};
    const V3 sideR = right_;
    if (h.lethal) { dead = true; knock_ = true; }
    auto grabSide = [&](int hurtPart) { woundHand_ = (hurtPart == L_ELB || hurtPart == L_KNEE || hurtPart == L_SH) ? R_HAND : L_HAND; };

    if (h.cause == Cause::Shot || h.cause == Cause::Melee) {
        const float sev = Cl(h.severity, 0.f, 1.f);
        float dv = Cl(.9f + sev * 2.4f, .9f, 3.6f) * (h.cause == Cause::Melee ? .8f : 1.f);
        int nr = Near(p, h.pos);
        Kick(nr, Ml(dh, dv));
        Kick(PELVIS, Ml(dh, dv * .45f)); Kick(CHEST, Ml(dh, dv * .35f));
        float R1 = Rand();
        switch (h.region) {
            case Region::Head:
                Kick(HEAD, Ad(Ml(dh, dv * .9f), Ml(up, .25f)));
                if (h.lethal) { act_ = .12f; actTarget_ = 0; actRate_ = 6; legTarget_ = 0; collapsed_ = true; twitch_ = 1.1f + Rand() * .8f; grabOnLie_ = true; wound_ = HEAD; woundHand_ = Rand() < .5f ? L_HAND : R_HAND; }
                else { hunch_ = .1f; wound_ = HEAD; woundHand_ = Rand() < .5f ? L_HAND : R_HAND; grab_ = .3f; holdT_ = std::max(holdT_, .45f + R1 * .25f); knock_ = knock_ || sev > .6f; }
                break;
            case Region::Gut:
                hunch_ = Cl(hunch_ + .16f + sev * .2f, 0.f, .34f); wound_ = SPINE; bothHands_ = true; grab_ = std::max(grab_, .3f);
                if (h.lethal) { holdT_ = .7f + R1 * .7f; kneel_ = R1 < .6f; kneelT_ = .8f + Rand() * .9f; shock_ = R1 < .3f ? 1.f : 0.f; lastT_ = (h.armed && Rand() < .3f) ? holdT_ : 0; }
                else { holdT_ = std::max(holdT_, .55f + sev * .5f); knock_ = knock_ || sev > .6f; }
                break;
            case Region::Chest:
            case Region::Body:
            default:
                wound_ = CHEST; woundHand_ = Rand() < .5f ? L_HAND : R_HAND; grab_ = std::max(grab_, .25f); hunch_ = Cl(hunch_ + .05f, 0.f, .2f);
                if (h.lethal) { holdT_ = .45f + R1 * .8f; shock_ = R1 < .45f ? 1.f : 0.f; kneel_ = Rand() < .4f; kneelT_ = .8f + Rand() * 1.f; bothHands_ = shock_ > 0; lastT_ = (h.armed && Rand() < .3f) ? holdT_ : 0; }
                else { holdT_ = std::max(holdT_, .4f + sev * .45f); knock_ = knock_ || sev > .65f; }
                break;
            case Region::LegL:
            case Region::LegR: {
                int sd = h.region == Region::LegL ? 0 : 1;
                legStr_[sd] = h.lethal ? .05f : std::min(legStr_[sd], std::max(.2f, .6f - sev));
                wound_ = sd ? R_KNEE : L_KNEE; grabSide(wound_); grab_ = std::max(grab_, .3f); hunch_ = Cl(hunch_ + .2f, 0.f, .3f);
                holdT_ = std::max(holdT_, h.lethal ? .35f + R1 * .35f : .55f);
                knock_ = knock_ || h.lethal || sev > .35f;
                kneel_ = h.lethal && R1 < .5f; kneelT_ = .6f + Rand() * .6f;
                Kick(sd ? R_FOOT : L_FOOT, Ml(dh, dv * .6f));
                break;
            }
            case Region::ArmL:
            case Region::ArmR: {
                int sd = h.region == Region::ArmL ? 0 : 1;
                wound_ = sd ? R_ELB : L_ELB; grabSide(wound_); grab_ = std::max(grab_, .3f);
                Kick(sd ? R_SH : L_SH, Ml(dh, dv * .8f)); Kick(CHEST, Ml(sideR, (sd ? 1.f : -1.f) * -.5f * dv * .3f));
                if (sd == 1 && h.armed && gunHeld && Rand() < .6f) { gunHeld = false; gunP = p[R_HAND]; gunV = Ml(dh, 1.5f); gunYaw = drawYaw_; }
                if (h.lethal) { holdT_ = .4f + R1 * .6f; kneel_ = R1 < .35f; kneelT_ = .7f + Rand() * .7f; }
                else holdT_ = std::max(holdT_, .4f);
                break;
            }
        }
        if (!h.lethal) maxT_ = std::max(maxT_, lastHit_ + 2.2f);
        if (h.lethal && holdT_ <= 0 && !collapsed_) holdT_ = .4f;
    } else if (h.cause == Cause::Car) {
        // atropelamento: o impacto pega as pernas primeiro; o tronco "fica para trás" e o corpo não rola por cima do capô
        float sp = Cl(h.speed, 2.f, 12.f);
        V3 d = Nm({h.dir.x, 0, h.dir.z});
        const float wgt[NP] = {.95f, .8f, .62f, .5f, .6f, .6f, .5f, .5f, .45f, .45f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f};
        for (int i = 0; i < NP; i++) Kick(i, Ml(d, sp * wgt[i]));
        Kick(PELVIS, Ml(up, Cl(sp * .18f, 0.f, 3.f)));
        Kick(L_KNEE, Ml(up, sp * .1f)); Kick(R_KNEE, Ml(up, sp * .1f));
        Kick(HEAD, Ml(d, -sp * .15f));  // a cabeça balança para trás
        act_ = std::min(act_, .35f); actTarget_ = 0; actRate_ = 4.5f; legTarget_ = 0; knock_ = true; holdT_ = .12f; brace_ = 1.f;
        hunch_ = 0; grab_ = 0; shock_ = 0; kneel_ = false; lastT_ = 0;
        if (h.lethal) { twitch_ = .9f; }
    } else if (h.cause == Cause::Fall) {
        knock_ = true; holdT_ = std::max(holdT_, .3f); brace_ = 1.f; hunch_ = .05f;
        if (h.lethal) { act_ = std::min(act_, .2f); actTarget_ = 0; collapsed_ = true; twitch_ = .8f; }
    } else {  // explosão: mãos protegendo a cabeça, corpo jogado
        float sp = Cl(h.speed, 2.f, 14.f);
        V3 d = Nm({h.dir.x, h.dir.y * .4f + .5f, h.dir.z});
        for (int i = 0; i < NP; i++) Kick(i, Ml(d, sp * (i == HEAD ? .8f : 1.f)));
        cover_ = 1.5f; knock_ = true; holdT_ = .35f; act_ = std::min(act_, .6f); actRate_ = 3.5f; lastT_ = 0;
        if (h.lethal) { act_ = .2f; }
    }
    if (h.lethal) {
        knock_ = true; dead = true;
        if (holdT_ <= 0 && !collapsed_) holdT_ = .25f;
    }
}

// ------------------------------------------------------------------ enquadramento ------------------------------------------------------------------
void Rag::Frame(float h) {
    V3 u = Nm(Sb(p[CHEST], p[PELVIS]));
    if (Ln(u) < .5f) u = {0, 1, 0};
    V3 r = Ad(Sb(p[R_HIP], p[L_HIP]), Sb(p[R_SH], p[L_SH]));
    r = Nm(Sb(r, Ml(u, Dot(r, u))));
    if (Ln(r) < .5f) r = right_;
    up_ = u; right_ = r; fwd_ = Nm(Cross(u, r));
    tilt_ = u.y;
    if (std::hypot(r.x, r.z) > .4f) psi_ = std::atan2(-r.z, r.x);
    float dy = AngDiff(drawYaw_, psi_ - g.yaw0);
    drawYaw_ += dy * (h > 0 ? std::min(1.f, 14.f * h) : 1.f);
}

void Rag::BeginCollapse() {
    collapsed_ = true; actTarget_ = 0;
    actRate_ = 1.f / (.45f + Rand() * .4f);
    legTarget_ = 0;
    if (kneel_ && dead) { legTarget_ = .55f; }
    if (!dead) brace_ = std::max(brace_, tilt_ < .8f ? 1.f : .5f);
}

// ------------------------------------------------------------------ passo de simulação ------------------------------------------------------------------
void Rag::Step(float dt, const MapSF& map, const PeopleNav* nav) {
    if (!on || settled_) return;
    acc_ += std::min(dt, .1f);
    int n = 0;
    while (acc_ >= kStep && n < 8) { Sub(kStep, map); acc_ -= kStep; n++; }
    if (acc_ > kStep) acc_ = 0;
    // colisão com prédios (caixas do mapa): empurra os pontos para fora e zera a velocidade contra a parede
    if (nav) {
        for (int i = 0; i < NP; i++) {
            float x = p[i].x, z = p[i].z;
            nav->PushOut(x, z, .14f);
            map.ClampToBounds(x, z);
            if (std::fabs(x - p[i].x) > 1e-4f || std::fabs(z - p[i].z) > 1e-4f) {
                float dx = x - p[i].x, dz = z - p[i].z, l = std::hypot(dx, dz);
                if (l > 1e-5f) { float vn = v[i].x * dx / l + v[i].z * dz / l; if (vn < 0) { v[i].x -= vn * dx / l; v[i].z -= vn * dz / l; } }
                p[i].x = x; p[i].z = z;
            }
        }
    }
    if (!gunHeld) {
        float gy = map.HeightAt(gunP.x, gunP.z) + .05f;
        float s = dt;
        gunV.y -= kG * s; gunP = Ad(gunP, Ml(gunV, s));
        if (gunP.y < gy) { gunP.y = gy; gunV.y = 0; gunV.x *= .85f; gunV.z *= .85f; }
    }
}

void Rag::Sub(float h, const MapSF& map) {
    t_ += h; lastHit_ += h;
    if (stepCd_ > 0) stepCd_ -= h;
    blendIn_ += h / .08f;
    Frame(h);

    const float H0 = g.pelvisH * (crouch_ ? .72f : 1.f);
    const float gyP = map.HeightAt(p[PELVIS].x, p[PELVIS].z);
    const float pel = p[PELVIS].y - gyP;
    lying_ = pel < .42f;
    const float spd = std::hypot(v[PELVIS].x, v[PELVIS].z);

    // ---- máquina de estados da reação ----
    if (recovering_) {
        recT_ += h;
        if (recT_ >= recDur_) { finished_ = true; }
        // (a animação assume; o corpo simulado só acompanha)
        actTarget_ = 0;
    } else {
        if (holdT_ > 0) { holdT_ -= h; if (holdT_ <= 0 && !collapsed_) { if (dead || knock_) BeginCollapse(); } }
        if (!collapsed_ && !dead && !knock_ && holdT_ <= 0) {  // balançou o bastante? volta para a animação
            bool stable = tilt_ > .84f && pel > .78f * standH_ && spd < 1.6f;
            calmT_ = stable ? calmT_ + h : 0;
            if (calmT_ > .12f) { recovering_ = true; recT_ = 0; recDur_ = .3f; }
            else if (lastHit_ > maxT_) { knock_ = true; BeginCollapse(); }
        }
        if (!collapsed_ && lastHit_ > .2f && (tilt_ < .5f || pel < .45f * standH_)) { knock_ = knock_ || !dead; BeginCollapse(); }
        if (collapsed_ && !dead) {  // vivo e caído: espera um pouco e levanta
            if (lying_ && act_ < .08f) lieT_ += h;
            if (lieT_ > 1.7f + (knock_ ? .6f : 0.f)) { recovering_ = true; recT_ = 0; recDur_ = .85f; }
        }
        if (kneel_ && collapsed_ && kneelT_ > 0) { kneelT_ -= h; if (kneelT_ <= 0) { legTarget_ = 0; kneel_ = false; } }
    }
    if (!collapsed_ && actTarget_ > act_) actRate_ = 3.f;
    act_ += Cl(actTarget_ - act_, -actRate_ * h, actRate_ * h);
    actLeg_ += Cl(legTarget_ * ((legStr_[0] + legStr_[1]) * .5f) - actLeg_, -std::max(actRate_, 2.f) * h, 2.5f * h);
    if (!collapsed_ && !recovering_) { legTarget_ = 1; }
    if (lastT_ > 0) { lastT_ -= h; if (lastT_ <= 0 && dead && gunHeld) { gunHeld = false; gunP = p[R_HAND]; gunV = Ml(fwd_, 1.2f); gunYaw = drawYaw_; } }
    if (dead && collapsed_ && gunHeld && act_ < .25f && lastT_ <= 0) { gunHeld = false; gunP = p[R_HAND]; gunV = {0, 0, 0}; gunYaw = drawYaw_; }
    float standT = H0 * (.5f + .5f * std::min(legStr_[0], legStr_[1]) * 1.f);
    standT = std::min(standT, H0 * (.58f + .42f * (legStr_[0] + legStr_[1]) * .5f));
    if (kneel_ && collapsed_) standT = H0 * .52f;
    standH_ += (standT - standH_) * std::min(1.f, h * 4.f);
    shock_ = std::max(0.f, shock_);
    if (cover_ > 0) cover_ -= h;
    if (grabOnLie_) grab_ += ((lying_ && act_ < .1f ? 1.f : 0.f) - grab_) * std::min(1.f, h * 6.f);
    else if (wound_ >= 0) grab_ += ((collapsed_ && act_ < .05f && !dead ? .4f : 1.f) - grab_) * std::min(1.f, h * 8.f);
    brace_ += (((tilt_ < .78f && act_ > .15f && !dead) || (knock_ && !collapsed_ && !dead && cover_ <= 0 && lastHit_ < .6f && tilt_ < .85f) ? 1.f : (brace_ > .9f && act_ > .15f && !collapsed_ ? 1.f : 0.f)) - brace_) * std::min(1.f, h * 9.f);
    if (collapsed_ && act_ < .1f) brace_ += (0 - brace_) * std::min(1.f, h * 6.f);
    if (hunch_ > 0 && !collapsed_) hunch_ = std::max(hunch_, 0.f);

    // ---- passos (ponto de captura) ----
    V3 com = Ad(Ad(Ml(p[PELVIS], .35f), Ml(p[SPINE], .2f)), Ad(Ml(p[CHEST], .3f), Ml(p[HEAD], .15f)));
    V3 comV = Ad(Ad(Ml(v[PELVIS], .35f), Ml(v[SPINE], .2f)), Ad(Ml(v[CHEST], .3f), Ml(v[HEAD], .15f)));
    const int FT[2] = {L_FOOT, R_FOOT};
    const float legE = actLeg_;
    bool nearG = false;   // no ar (queda, arremesso) os pés não plantam nem dão passos
    for (int f = 0; f < 2; f++) if (p[FT[f]].y - map.HeightAt(p[FT[f]].x, p[FT[f]].z) - g.footR < .3f) nearG = true;
    bool pinFeet = legE > .22f && tilt_ > .55f && !recovering_ && nearG;
    for (int f = 0; f < 2; f++) {
        Foot& ft = foot_[f];
        float gF = map.HeightAt(p[FT[f]].x, p[FT[f]].z);
        if (!pinFeet || legStr_[f] < .3f) { ft.planted = false; ft.t = 0; ft.to = p[FT[f]]; continue; }
        if (!ft.planted && ft.t == 0) { ft.planted = true; ft.plant = p[FT[f]]; ft.plant.y = gF; }
    }
    if (pinFeet && stepCd_ <= 0 && shock_ <= 0) {
        bool swinging = (!foot_[0].planted && foot_[0].t > 0) || (!foot_[1].planted && foot_[1].t > 0);
        if (!swinging) {
            V3 S{0, 0, 0}; int cnt = 0;
            for (int f = 0; f < 2; f++) if (foot_[f].planted) { S = Ad(S, foot_[f].plant); cnt++; }
            if (cnt) S = Ml(S, 1.f / cnt); else S = com;
            V3 cap = Ad(com, Ml(comV, .28f));
            float d = std::hypot(cap.x - S.x, cap.z - S.z);
            if (d > .2f || cnt < 2) {
                int pick = -1; float bd = -1;
                for (int f = 0; f < 2; f++) {
                    if (legStr_[f] < .3f) continue;
                    float dd = std::hypot(cap.x - p[FT[f]].x, cap.z - p[FT[f]].z);
                    if (dd > bd) { bd = dd; pick = f; }
                }
                if (pick >= 0) {
                    Foot& ft = foot_[pick];
                    V3 side = Ml(right_, (pick ? 1.f : -1.f) * .1f);
                    V3 to = Ad(cap, side);
                    V3 dlt = Sb(to, p[FT[pick]]); dlt.y = 0;
                    float l = Ln(dlt); if (l > .75f) dlt = Ml(dlt, .75f / l);
                    ft.to = Ad(p[FT[pick]], dlt); ft.from = p[FT[pick]]; ft.planted = false; ft.t = 1e-4f;
                }
            }
        }
    }
    for (int f = 0; f < 2; f++) {
        Foot& ft = foot_[f];
        if (!ft.planted && ft.t > 0) {
            ft.t += h;
            float dur = .32f, u = Cl((ft.t) / dur, 0.f, 1.f);
            if (u >= 1.f) { ft.planted = true; ft.plant = ft.to; ft.plant.y = map.HeightAt(ft.to.x, ft.to.z); ft.t = 0; stepCd_ = .08f; }
        }
    }

    // ---- forças ----
    for (int i = 0; i < NP; i++) v[i].y -= kG * h;
    // arrasto
    for (int i = 0; i < NP; i++) { float d = std::max(0.f, 1.f - .25f * h); v[i] = Ml(v[i], d); }

    // peso do próprio corpo: os músculos do tronco/braços e das pernas seguram os pontos contra a gravidade (some quando o corpo amolece)
    {
        const float up = act_ * .96f, lg = actLeg_ * .96f;
        v[SPINE].y += kG * h * up; v[CHEST].y += kG * h * up; v[HEAD].y += kG * h * up;
        v[L_SH].y += kG * h * up; v[R_SH].y += kG * h * up;
        v[L_ELB].y += kG * h * up * .8f; v[R_ELB].y += kG * h * up * .8f; v[L_HAND].y += kG * h * up * .8f; v[R_HAND].y += kG * h * up * .8f;
        v[L_HIP].y += kG * h * lg; v[R_HIP].y += kG * h * lg;
        v[L_KNEE].y += kG * h * lg * legStr_[0]; v[R_KNEE].y += kG * h * lg * legStr_[1];
    }
    // músculos: cada ponto é puxado para a pose em pé (frente = psi), com agachar, tronco encurvado, mãos no ferimento, braços de proteção
    {
        const V3 Ru{std::cos(psi_), 0, -std::sin(psi_)}, Fu{-std::sin(psi_), 0, -std::cos(psi_)}, Up{0, 1, 0};
        const V3 P0 = p[PELVIS];
        const float sq = (H0 > 0 ? std::min(1.f, (standH_) / g.pelvisH) : 1.f);
        const float shk = 1.f + .5f * shock_;
        V3 lean = lean_;
        for (int i = 0; i < NP; i++) {
            if (i == PELVIS || kMuscle[i] <= 0) continue;
            float str = kMuscle[i] * act_ * shk;
            if (i == L_KNEE || i == R_KNEE) str *= legStr_[i == R_KNEE] * actLeg_;
            if (str < 1e-3f) continue;
            V3 loc = g.loc[i];
            V3 T = Ad(Ad(P0, Ml(Ru, loc.x)), Ad(Ml(Up, loc.y), Ml(Fu, loc.z)));
            // agachado / ajoelhado: a parte de cima desce junto com a pélvis (já está relativo à pélvis), pernas dobram
            if (i == L_KNEE || i == R_KNEE) T = Ad(T, Ml(Fu, .2f * (1.f - sq) + .02f));
            float w = kHunchW[i];
            if (w > 0) { T = Ad(T, Ml(Fu, hunch_ * w)); T.y -= hunch_ * w * .25f; T = Ad(T, Ml(lean, w)); }
            float sm = str, dm = str;
            // mãos
            if (i == L_HAND || i == R_HAND || i == L_ELB || i == R_ELB) {
                const bool right = (i == R_HAND || i == R_ELB), hand = (i == L_HAND || i == R_HAND);
                // padrão: braços semi-flexionados (arma abaixada na direita, apoio na esquerda)
                T = Ad(T, Ml(Fu, hand ? (right ? .3f : .2f) : .1f)); T.y += hand ? .18f : .08f;
                if (lastT_ > 0 && gunHeld) {  // "último tiro": a mão direita mira em quem atirou
                    V3 ch = p[CHEST];
                    if (i == R_HAND) { T = Ad(Ad(ch, Ml(aimDir, .62f)), Ml(Up, .02f)); sm *= 2.2f; }
                    else if (i == R_ELB) { T = Ad(Ad(ch, Ml(aimDir, .28f)), Ad(Ml(right_, .22f), Ml(Up, -.1f))); sm *= 1.6f; }
                    else if (i == L_HAND) { T = Ad(Ad(ch, Ml(aimDir, .5f)), Ad(Ml(right_, -.05f), Ml(Up, -.03f))); sm *= 1.5f; }
                }
                if (!gunHeld && i == R_HAND) { T = Ad(T, Ml(Fu, -.1f)); }
                if (brace_ > .01f) {
                    V3 dir = Nm({comV.x + lean.x * 2, 0, comV.z + lean.z * 2});
                    if (Ln(dir) < .2f) dir = Fu;
                    V3 ch = p[CHEST];
                    float sd = (i == L_HAND || i == L_ELB) ? -1.f : 1.f;
                    V3 Tb = hand ? Ad(Ad(ch, Ml(dir, .6f)), Ad(Ml(Up, -.22f), Ml(right_, sd * .2f))) : Ad(Ad(ch, Ml(dir, .3f)), Ad(Ml(Up, -.12f), Ml(right_, sd * .3f)));
                    T = LpV(T, Tb, brace_); sm *= 1.f + brace_ * .6f;
                }
                if (cover_ > 0) {
                    float c = Cl(cover_ * 3.f, 0.f, 1.f);
                    float sd = (i == L_HAND || i == L_ELB) ? -1.f : 1.f;
                    V3 hd = p[HEAD];
                    V3 Tc = hand ? Ad(Ad(hd, Ml(Up, .22f)), Ad(Ml(right_, sd * .1f), Ml(fwd_, .08f))) : Ad(Ad(hd, Ml(Up, .02f)), Ad(Ml(right_, sd * .26f), Ml(fwd_, .15f)));
                    T = LpV(T, Tc, c); sm *= 1.f + c;
                }
                if (wound_ >= 0 && grab_ > .01f && hand) {
                    bool use = (i == woundHand_) || (bothHands_ && (wound_ == SPINE || wound_ == CHEST || wound_ == HEAD));
                    if (use) {
                        V3 W = p[wound_];
                        if (wound_ == L_KNEE || wound_ == R_KNEE || wound_ == L_ELB || wound_ == R_ELB) W = Ad(W, Ml(up_, wound_ == L_KNEE || wound_ == R_KNEE ? .12f : 0.f));
                        else if (wound_ == CHEST) W = Ad(W, Ad(Ml(fwd_, .13f), Ml(right_, i == L_HAND ? -.06f : .06f)));
                        else if (wound_ == SPINE) W = Ad(W, Ad(Ml(fwd_, .14f), Ml(right_, i == L_HAND ? -.07f : .07f)));
                        else if (wound_ == HEAD) W = Ad(W, Ml(right_, (i == L_HAND ? -.1f : .1f)));
                        T = LpV(T, W, grab_); sm *= 1.f + grab_ * 1.4f;
                    }
                }
                // o cotovelo acompanha o caminho da mão
                if (!hand) {
                    int hnd = (i == L_ELB) ? L_HAND : R_HAND, sh = (i == L_ELB) ? L_SH : R_SH;
                    (void)hnd; (void)sh;
                }
            }
            V3 d = Sb(T, p[i]);
            float dist = Ln(d);
            if (dist > .7f) d = Ml(d, .7f / dist);
            v[i] = Ad(v[i], Ml(d, 115.f * sm * h));
            v[i] = Sb(v[i], Ml(Sb(v[i], v[PELVIS]), Cl(11.f * dm * h, 0.f, .6f)));
        }
        // cotovelos seguem o ponto médio da mão-ombro (com leve dobra para fora)
        for (int s = 0; s < 2; s++) {
            int sh = s ? R_SH : L_SH, el = s ? R_ELB : L_ELB, hd = s ? R_HAND : L_HAND;
            float str = .45f * act_ * shk;
            if (str < 1e-3f) continue;
            V3 mid = Ml(Ad(p[sh], p[hd]), .5f);
            V3 T = Ad(Ad(mid, Ml(right_, (s ? 1.f : -1.f) * .08f)), Ad(Ml(up_, -.05f), Ml(fwd_, -.1f * (1.f - Cl(brace_, 0.f, 1.f)))));
            V3 d = Sb(T, p[el]);
            v[el] = Ad(v[el], Ml(d, 90.f * str * h));
        }
    }

    // apoio da pélvis: as pernas empurram o corpo para cima enquanto o pé está no chão
    {
        float gF = 0; int cntF = 0; bool near = false;
        for (int f = 0; f < 2; f++) {
            float gg = map.HeightAt(p[FT[f]].x, p[FT[f]].z);
            gF += gg; cntF++;
            if (p[FT[f]].y < gg + g.footR + .22f) near = true;
        }
        gF /= std::max(1, cntF);
        float eff = actLeg_ * std::min(1.f, .35f + .65f * std::max(legStr_[0], legStr_[1])) * (recovering_ ? 0.f : 1.f);
        if (eff > .02f && near && tilt_ > .45f) {
            float yDes = gF + standH_;
            float a = (170.f * (yDes - p[PELVIS].y) - 22.f * v[PELVIS].y + kG) * eff;
            a = Cl(a, -6.f, 26.f);
            v[PELVIS].y += a * h;
            // equilíbrio horizontal ("estratégia do tornozelo"): puxa o centro de massa para o polígono de apoio, mas só até um limite
            if (shock_ <= 0 || true) {
                V3 S{0, 0, 0}; int cnt = 0;
                for (int f = 0; f < 2; f++) if (foot_[f].planted) { S = Ad(S, foot_[f].plant); cnt++; }
                if (cnt) {
                    S = Ml(S, 1.f / cnt);
                    float dx = S.x - com.x, dz = S.z - com.z, dist = std::hypot(dx, dz);
                    float fa = Cl(1.f - (dist - .14f) / .24f, 0.f, 1.f);
                    float ax = (46.f * dx - 9.f * comV.x) * fa * eff, az = (46.f * dz - 9.f * comV.z) * fa * eff;
                    float am = std::hypot(ax, az), lim = 8.f * eff;
                    if (am > lim) { ax *= lim / am; az *= lim / am; }
                    v[PELVIS].x += ax * h; v[PELVIS].z += az * h;
                    v[CHEST].x += ax * h * .5f; v[CHEST].z += az * h * .5f;
                }
            }
        }
    }

    // ---- integra + restrições ----
    V3 q[NP], po[NP];
    float inv[NP];
    for (int i = 0; i < NP; i++) {
        po[i] = p[i]; q[i] = Ad(p[i], Ml(v[i], h)); inv[i] = g.inv[i];
    }
    // pés plantados são quase imóveis (atrito/apoio)
    for (int f = 0; f < 2; f++) {
        int i = FT[f];
        if (foot_[f].planted && pinFeet) {
            q[i].x = Lp(q[i].x, foot_[f].plant.x, .6f); q[i].z = Lp(q[i].z, foot_[f].plant.z, .6f);
            inv[i] *= .06f;
        } else if (!foot_[f].planted && foot_[f].t > 0 && pinFeet) {
            float u = Cl(foot_[f].t / .32f, 0.f, 1.f), s = u * u * (3 - 2 * u);
            V3 tg = LpV(foot_[f].from, foot_[f].to, s);
            float lift = std::sin(u * kPi) * .13f;
            float gg = map.HeightAt(tg.x, tg.z);
            q[i] = {Lp(q[i].x, tg.x, .7f), Lp(q[i].y, gg + g.footR + lift, .7f), Lp(q[i].z, tg.z, .7f)};
            inv[i] *= .2f;
        }
    }
    for (int it = 0; it < 6; it++) {
        for (const Con& c : g.cons) {
            V3 d = Sb(q[c.b], q[c.a]);
            float l = Ln(d);
            if (l < 1e-6f) continue;
            float tgt = l < c.lo ? c.lo : (l > c.hi ? c.hi : l);
            if (tgt == l) continue;
            float w = inv[c.a] + inv[c.b];
            if (w < 1e-8f) continue;
            float corr = (l - tgt) / (l * w) * c.k;
            q[c.a] = Ad(q[c.a], Ml(d, corr * inv[c.a]));
            q[c.b] = Sb(q[c.b], Ml(d, corr * inv[c.b]));
        }
        // joelhos e cotovelos só dobram para o lado certo (frente / para trás)
        for (int s = 0; s < 2; s++) {
            int hp = s ? R_HIP : L_HIP, kn = s ? R_KNEE : L_KNEE, ft = s ? R_FOOT : L_FOOT;
            V3 mid = Ml(Ad(q[hp], q[ft]), .5f);
            float off = Dot(Sb(q[kn], mid), fwd_);
            float need = .015f - off;
            if (need > 0) { V3 m = Ml(fwd_, need * .8f); q[kn] = Ad(q[kn], m); }
            int sh = s ? R_SH : L_SH, el = s ? R_ELB : L_ELB, hd = s ? R_HAND : L_HAND;
            V3 midA = Ml(Ad(q[sh], q[hd]), .5f);
            float offA = Dot(Sb(q[el], midA), fwd_);
            float needA = offA - (-.0f);
            if (needA > 0 && Ln(Sb(q[hd], q[sh])) > .05f) { V3 m = Ml(fwd_, -needA * .5f); q[el] = Ad(q[el], m); }
        }
        // chão (terreno): nunca atravessa
        for (int i = 0; i < NP; i++) {
            float gy = map.HeightAt(q[i].x, q[i].z) + g.rad[i];
            if (q[i].y < gy) { q[i].y = gy; }
        }
    }
    // ---- velocidades, contato e atrito ----
    bool anyContact = false;
    const bool wasAir = airT_ > .25f;
    for (int i = 0; i < NP; i++) {
        V3 nv = Ml(Sb(q[i], po[i]), 1.f / h);
        float gy = map.HeightAt(q[i].x, q[i].z) + g.rad[i];
        bool c = q[i].y <= gy + .004f;
        contact_[i] = c;
        if (c) {
            anyContact = true;
            if (nv.y < 0) nv.y = 0;
            // impacto: guarda a maior velocidade vertical de pouso (pélvis/peito/cabeça) para dano de queda
            if (v[i].y < -3.f && wasAir) landV_ = std::max(landV_, -v[i].y);
            float mu = (i == L_FOOT || i == R_FOOT) ? (foot_[i == R_FOOT].planted && pinFeet ? 20.f : 8.f) : 6.f;
            float k = std::exp(-mu * h); nv.x *= k; nv.z *= k;
            // terreno inclinado: o corpo caído desliza ladeira abaixo (rolar morro abaixo, mais devagar)
            float s = 1.2f;
            float hx = map.HeightAt(q[i].x + s, q[i].z) - map.HeightAt(q[i].x - s, q[i].z), hz = map.HeightAt(q[i].x, q[i].z + s) - map.HeightAt(q[i].x, q[i].z - s);
            float gx = hx / (2 * s), gz = hz / (2 * s), sl = std::hypot(gx, gz);
            if (sl > .55f && act_ < .3f) {
                float ny = 1.f / std::sqrt(1.f + sl * sl);
                float ax = -gx * ny * ny * kG * .45f, az = -gz * ny * ny * kG * .45f;
                nv.x += ax * h; nv.z += az * h;
            }
        }
        v[i] = nv; p[i] = q[i];
    }
    if (anyContact) airT_ = 0; else airT_ += h;
    if (contact_[PELVIS] || contact_[CHEST]) { /* pousou */ }
    if (!anyContact || airT_ > 0) {}

    // espasmos das pernas quando está no chão e mole (reação à morte)
    if (twitch_ > 0 && lying_ && act_ < .15f) {
        twitch_ -= h; twitchCd_ -= h;
        if (twitchCd_ <= 0) {
            twitchCd_ = .07f + Rand() * .07f;
            int fts[4] = {L_FOOT, R_FOOT, L_KNEE, R_KNEE};
            int k = fts[(int)(Rand() * 3.99f)];
            float s = (.5f + Rand() * .9f) * (twitch_ > .4f ? 1.f : .5f);
            v[k].y += s; v[k].x += (Rand() - .5f) * s * .5f; v[k].z += (Rand() - .5f) * s * .5f;
        }
    }

    // ---- repouso: corpo parado no chão não precisa mais de simulação ----
    if (collapsed_ && act_ < .02f && actLeg_ < .02f && lying_ && twitch_ <= 0) {
        float m = 0; for (int i = 0; i < NP; i++) m = std::max(m, Ln(v[i]));
        still_ = m < .12f ? still_ + h : 0;
        if (still_ > .8f && !(recovering_)) { settled_ = true; for (int i = 0; i < NP; i++) v[i] = {0, 0, 0}; }
    } else still_ = 0;
}

}  // namespace euph
