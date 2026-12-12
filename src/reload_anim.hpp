// Coreografia das recargas (puro cálculo, sem raylib): onde a mão esquerda está, como a arma balança,
// qual prop aparece na mão (pente velho, pente novo, cartucho...) e em que instante acontecem os eventos
// (jogar o pente fora, encaixar, armar o ferrolho, cartucho entrando, tambor despejando).
//
// Tudo é função do progresso t da recarga (0..1). O Player usa Eval() para posicionar a mão e a arma;
// o WeaponSystem usa Events() para soltar o pente no mundo, cápsulas e sons. As duas usam o MESMO plano,
// por isso o pente só sai da mão no instante em que a mão o solta.
//
// Espaço "lg": o mesmo de ApplyHold (relativo a Gp, girado pela arma; unidades em metros do mundo).
// Espaço "modelo": coordenadas das primitivas em weapon_data.inc. ToLg() converte (escala da arma e
// deslocamento entre a origem do modelo = mão direita e Gp).
#pragma once
#include <cmath>
#include <cstring>

#include "math3d.hpp"

namespace RA {

constexpr float kHeldScale = 2.1f * (1.8f / 3.29f);  // igual a WeaponSystem::kHeldScale

enum Kind { kMag = 0, kPistol, kShell, kBolt, kRevolver };
enum Prop { kPropNone = 0, kPropOldMag, kPropNewMag, kPropShell, kPropLoader };
enum Evt {
    kEvOut = 1,    // pente velho sai da arma / da mão e cai no chão
    kEvIn = 2,     // pente novo encaixou (clack)
    kEvRack = 4,   // ferrolho / ferrolho de ação / bomba / tambor fechou (clack metálico)
    kEvShell = 8,  // um cartucho entrou (escopeta, sniper)
    kEvDump = 16   // revólver: as cápsulas caem do tambor
};

struct Spec {
    const char* key;
    Kind kind;
    V3 well;        // modelo: onde a mão segura o pente / onde fica o tambor (revólver)
    V3 bolt;        // modelo: alavanca de armar (ponto de pegada) e saída das cápsulas
    float boltBack; // modelo: curso do ferrolho para trás (+z)
    V3 port;        // modelo: onde o cartucho entra (escopeta/sniper)
    V3 propSize;    // modelo: tamanho do pente / cartucho / carregador rápido
    float magTilt;  // modelo: inclinação do pente (rad em X)
    int hideA, hideB;  // primitivas do pente que somem enquanto ele está fora (-1 = nenhuma)
    bool addMag;    // true: a malha ganha uma primitiva de pente (modelo original não tinha)
    bool casings;   // ejeta cápsula a cada tiro
};

inline const Spec& SpecFor(const char* key) {
    static const Spec t[] = {
        //  key     kind       well                  bolt                  back   port                 propSize                 tilt  hA  hB  add  cas
        {"ak",   kMag,      {0, -0.13f, -0.045f}, {0.02f, 0.05f, -0.05f}, 0.12f, {0, 0, 0},           {0.04f, 0.17f, 0.065f},  0.3f, 13, 14, false, true},
        {"pist", kPistol,   {0, -0.12f, -0.12f},  {0, 0.03f, -0.10f},     0.08f, {0, 0, 0},           {0.028f, 0.09f, 0.04f}, -0.2f, -1, -1, false, true},
        {"smg",  kMag,      {0, -0.11f, -0.15f},  {0, 0.05f, -0.12f},     0.10f, {0, 0, 0},           {0.034f, 0.14f, 0.05f},  0.0f,  5,  5, false, true},
        {"shot", kShell,    {0, -0.09f, -0.04f},  {0, -0.03f, -0.30f},    0.12f, {0, -0.07f, -0.04f}, {0.022f, 0.022f, 0.07f}, 0.0f, -1, -1, false, false},
        {"snip", kBolt,     {0, 0, 0},            {0.04f, 0.055f, -0.04f},0.12f, {0, 0.06f, -0.03f},  {0.016f, 0.016f, 0.07f}, 0.0f, -1, -1, false, false},
        {"lmg",  kMag,      {0, -0.10f, -0.05f},  {0.02f, 0.065f, -0.20f},0.15f, {0, 0, 0},           {0.06f, 0.10f, 0.26f},   0.0f,  3,  3, false, true},
        {"rev",  kRevolver, {-0.03f, 0.005f, -0.04f}, {0, 0.03f, 0.02f},  0.0f,  {0, 0, 0},           {0.032f, 0.032f, 0.05f}, 0.0f, -1, -1, false, false},
        {"dmr",  kMag,      {0, -0.09f, -0.06f},  {0.03f, 0.05f, -0.10f}, 0.12f, {0, 0, 0},           {0.032f, 0.11f, 0.05f},  0.1f, -1, -1, true,  true},
    };
    for (const Spec& s : t)
        if (std::strcmp(s.key, key) == 0) return s;
    return t[0];
}

inline V3 ToLg(const V3& p) { return {p.x * kHeldScale, p.y * kHeldScale - 0.08f, p.z * kHeldScale + 0.06f}; }

// Fração do tempo total da recarga: recarga "tática" (pente ainda tinha bala) é mais curta que a de pente vazio,
// e escopeta/sniper demoram proporcional ao número de cartuchos.
inline float TimeFactor(const Spec& s, bool empty, int shells, int magCap) {
    switch (s.kind) {
        case kMag: return empty ? 1.0f : 0.82f;
        case kPistol: return empty ? 1.0f : 0.8f;
        case kShell: return (0.34f + 0.66f * (float)shells / (float)(magCap > 0 ? magCap : 1)) * (empty ? 1.0f : 0.9f);
        case kBolt: return 0.45f + 0.55f * (float)shells / (float)(magCap > 0 ? magCap : 1);
        case kRevolver: return 1.0f;
    }
    return 1.0f;
}

struct Frame {
    V3 g{0, -0.045f, -0.221f};  // mão esquerda em lg (padrão = apoio no guarda-mão)
    float belt = 0;             // 0..1: mistura com o ponto do cinto (espaço do corpo, calculado pelo Player)
    float pitch = 0, roll = 0;  // somados à inclinação da arma
    V3 kick{0, 0, 0};           // deslocamento da arma + mão direita (lg)
    int prop = kPropNone;
    bool hideMag = false;       // esconde o pente que vem no modelo da arma
};

// ------------------------------------------------------------------ plano interno
namespace detail {

struct Pt {
    V3 g;
    float belt;
};
struct Key {
    float t;
    Pt p;
    float arc;  // elevação (lg y) no meio do trecho que começa nesta chave
};
struct GK {
    float t, pitch, roll;
    V3 kick;
};
struct Win {
    float a = 0, b = 0;
    bool has(float t) const { return t >= a && t < b; }
};
struct Plan {
    Key k[64];
    int nk = 0;
    GK gk[48];
    int ng = 0;
    Win oldMag, newMag, hide, shell[12];
    int nShell = 0;
    int shellProp = kPropShell;
    float evOut = -1, evIn = -1, evRack[3] = {-1, -1, -1}, evShell[12], evDump = -1;
    int nRack = 0;
    float tscale = 1.0f;  // tau = t * tscale (recarga tática corta o fim do plano)

    Plan() { for (float& e : evShell) e = -1; }
    void K(float t, const Pt& p, float arc = 0) { if (nk < 64) k[nk++] = {t, p, arc}; }
    void G(float t, float pitch, float roll, float kx = 0, float ky = 0, float kz = 0) {
        if (ng < 48) gk[ng++] = {t, pitch, roll, {kx, ky, kz}};
    }
    void Rack(float t) { if (nRack < 3) evRack[nRack++] = t; }
};

inline Pt Off(const Pt& p, float x, float y, float z) { return {{p.g.x + x, p.g.y + y, p.g.z + z}, p.belt}; }

inline void Build(const Spec& s, bool empty, int shells, Plan& p) {
    const Pt Fore{{0, -0.045f, -0.221f}, 0};
    const Pt Belt{{0, -0.2f, 0.0f}, 1};
    const Pt Well{ToLg(s.well), 0};
    const Pt WellLow = Off(Well, 0, -0.075f, 0.01f);
    const Pt Drop = Off(Well, -0.07f, -0.26f, 0.07f);
    const Pt Bolt{ToLg(s.bolt), 0};
    const Pt BoltBack = Off(Bolt, 0, 0.012f, s.boltBack * kHeldScale);
    const Pt Port{ToLg(s.port), 0};
    if (shells < 1) shells = 1;
    if (shells > 10) shells = 10;

    switch (s.kind) {
        case kMag: {
            // 0 apoio -> 0.09 mão no pente -> 0.15 solta -> 0.26 puxa e joga fora -> 0.44 cinto -> 0.5 pega o novo
            // -> 0.64 sobe com o pente -> 0.73 encaixa -> 0.82 puxão de conferência -> (armar) -> apoio
            p.K(0.00f, Fore);
            p.K(0.09f, Well, 0.03f);
            p.K(0.15f, Well);
            p.K(0.26f, Drop);
            p.K(0.44f, Belt, 0.05f);
            p.K(0.50f, Belt);
            p.K(0.64f, WellLow, 0.07f);
            p.K(0.73f, Well);
            p.K(0.78f, Off(Well, 0, -0.02f, 0));
            p.K(0.82f, Well);
            if (empty) {
                p.K(0.86f, Bolt, 0.03f);
                p.K(0.90f, BoltBack);
                p.K(0.94f, Bolt);
                p.K(1.00f, Fore, 0.02f);
                p.Rack(0.93f);
            } else {
                p.K(0.90f, Fore, 0.02f);
                p.tscale = 0.90f;
            }
            p.oldMag = {0.12f, 0.26f};
            p.newMag = {0.47f, 0.735f};
            p.hide = {0.12f, 0.735f};
            p.evOut = 0.26f;
            p.evIn = 0.735f;
            p.G(0.00f, 0, 0);
            p.G(0.08f, -0.12f, -0.35f);
            p.G(0.25f, -0.22f, -0.55f);
            p.G(0.45f, -0.15f, -0.40f);
            p.G(0.65f, -0.18f, -0.50f);
            p.G(0.725f, -0.18f, -0.50f, 0, 0, 0);
            p.G(0.74f, -0.10f, -0.42f, 0, 0.02f, 0.01f);  // encaixe: a arma dá um solavanco para cima
            p.G(0.79f, -0.10f, -0.30f);
            p.G(0.86f, -0.03f, -0.08f);
            p.G(0.90f, 0, 0);
            if (empty) {
                p.G(0.925f, 0, 0, 0, 0, 0);
                p.G(0.935f, 0.05f, 0, 0, -0.01f, -0.012f);  // ferrolho voltou: a arma "empina"
                p.G(0.97f, 0, 0);
            }
            p.G(1.00f, 0, 0);
            break;
        }
        case kPistol: {
            p.K(0.00f, Fore);
            p.K(0.08f, Well, 0.02f);
            p.K(0.14f, Well);                 // aperta a trava: o pente cai sozinho
            p.K(0.34f, Belt, 0.04f);
            p.K(0.40f, Belt);
            p.K(0.56f, WellLow, 0.05f);
            p.K(0.63f, Well);
            p.K(0.67f, Off(Well, 0, -0.015f, 0));
            if (empty) {
                p.K(0.72f, Bolt, 0.03f);
                p.K(0.77f, BoltBack);
                p.K(0.82f, Bolt);
                p.K(1.00f, Fore, 0.02f);
                p.Rack(0.80f);
            } else {
                p.K(0.78f, Fore, 0.02f);
                p.tscale = 0.78f;
            }
            p.newMag = {0.38f, 0.63f};
            p.evOut = 0.14f;
            p.evIn = 0.63f;
            p.G(0.00f, 0, 0);
            p.G(0.10f, -0.10f, -0.25f);
            p.G(0.40f, -0.08f, -0.20f);
            p.G(0.56f, -0.15f, -0.30f);
            p.G(0.62f, -0.15f, -0.30f);
            p.G(0.635f, -0.08f, -0.22f, 0, 0.015f, 0.008f);
            p.G(0.72f, 0, -0.08f);
            p.G(0.78f, 0, 0);
            if (empty) {
                p.G(0.79f, 0, 0);
                p.G(0.81f, 0.06f, 0, 0, -0.008f, -0.01f);
                p.G(0.86f, 0, 0);
            }
            p.G(1.00f, 0, 0);
            break;
        }
        case kShell:
        case kBolt: {
            const bool bolt = s.kind == kBolt;
            const Pt PortHand = bolt ? Off(Port, -0.025f, 0.02f, 0.0f) : Off(Port, 0, -0.055f, 0.0f);
            const Pt Pump = Fore;
            const Pt PumpBack = Off(Fore, 0, 0, 0.12f);
            float t0 = 0.10f, t1 = bolt ? 0.72f : 0.82f;
            p.K(0.00f, Fore);
            if (bolt) {  // abre o ferrolho: mão por cima, puxa para trás
                p.K(0.07f, Bolt, 0.05f);
                p.K(0.12f, BoltBack);
                p.Rack(0.12f);
                p.K(0.15f, BoltBack);
                t0 = 0.20f;
            } else {
                p.K(0.08f, Belt, 0.03f);
            }
            const float w = (t1 - t0) / (float)shells;
            for (int i = 0; i < shells; i++) {
                const float a = t0 + i * w;
                p.K(a, Belt);
                p.K(a + 0.18f * w, Belt);                 // pega o cartucho
                p.K(a + 0.62f * w, PortHand, 0.06f);      // leva até a janela de carga
                p.K(a + 0.74f * w, PortHand);             // empurra
                p.shell[p.nShell] = {a + 0.15f * w, a + 0.72f * w};
                p.evShell[p.nShell] = a + 0.72f * w;
                p.nShell++;
            }
            p.shellProp = kPropShell;
            p.G(0.00f, 0, 0);
            p.G(t0 - 0.04f, -0.05f, bolt ? -0.30f : -0.50f);
            for (int i = 0; i < shells; i++) {
                const float a = t0 + i * w;
                p.G(a + 0.70f * w, -0.05f, bolt ? -0.30f : -0.50f);
                p.G(a + 0.76f * w, -0.05f, bolt ? -0.30f : -0.50f, 0, 0.012f, 0.004f);  // cada cartucho dá um tranco
                p.G(a + 0.92f * w, -0.05f, bolt ? -0.30f : -0.50f);
            }
            if (bolt) {
                p.K(0.79f, BoltBack, 0.04f);
                p.K(0.86f, Bolt);                          // empurra e fecha
                p.K(0.90f, Off(Bolt, 0, -0.02f, 0));       // baixa a alavanca
                p.K(1.00f, Fore, 0.03f);
                p.Rack(0.86f);
                p.G(0.79f, -0.03f, -0.15f);
                p.G(0.865f, 0, 0, 0, -0.01f, -0.01f);
                p.G(1.00f, 0, 0);
                p.evIn = -1;
            } else if (empty) {
                p.K(0.86f, Pump, 0.03f);
                p.K(0.90f, PumpBack);                      // bomba para trás...
                p.K(0.95f, Pump);                          // ...e para frente
                p.K(1.00f, Fore);
                p.Rack(0.93f);
                p.G(t1 + 0.02f, -0.03f, -0.12f);
                p.G(0.90f, 0, 0);
                p.G(0.93f, 0, 0, 0, 0, 0.03f);
                p.G(0.95f, 0.04f, 0, 0, -0.008f, -0.02f);
                p.G(1.00f, 0, 0);
            } else {
                p.K(0.90f, Fore, 0.02f);
                p.tscale = 0.90f;
                p.G(t1 + 0.02f, -0.03f, -0.12f);
                p.G(0.90f, 0, 0);
                p.G(1.00f, 0, 0);
            }
            break;
        }
        case kRevolver: {
            const Pt Cyl = Off(Well, -0.03f, -0.02f, 0.0f);
            p.K(0.00f, Fore);
            p.K(0.10f, Cyl, 0.03f);
            p.K(0.28f, Cyl);
            p.K(0.36f, Belt, 0.04f);
            p.K(0.42f, Belt);                              // pega o carregador rápido
            p.K(0.60f, Off(Cyl, 0, 0.0f, 0.0f), 0.06f);
            p.K(0.66f, Off(Cyl, 0, -0.012f, 0));           // encaixa as 6 balas
            p.K(0.74f, Cyl);                               // fecha o tambor
            p.K(0.90f, Fore, 0.02f);
            p.K(1.00f, Fore);
            p.newMag = {0.40f, 0.65f};
            p.shellProp = kPropLoader;
            p.evDump = 0.22f;
            p.evIn = 0.66f;
            p.Rack(0.745f);
            p.G(0.00f, 0, 0);
            p.G(0.12f, 0.45f, -0.35f);
            p.G(0.30f, 0.55f, -0.35f);                     // cano para cima: as cápsulas caem
            p.G(0.60f, 0.30f, -0.35f);
            p.G(0.665f, 0.28f, -0.33f, 0, 0.012f, 0.004f);
            p.G(0.745f, 0.25f, -0.30f, 0, 0.012f, 0.0f);
            p.G(0.86f, 0, 0);
            p.G(1.00f, 0, 0);
            break;
        }
    }
}

inline float Ease(float x) { x = x < 0 ? 0 : (x > 1 ? 1 : x); return x * x * (3 - 2 * x); }

}  // namespace detail

inline Frame Eval(const Spec& s, float t, bool empty, int shells) {
    detail::Plan p;
    detail::Build(s, empty, shells, p);
    const float tau = (t < 0 ? 0 : (t > 1 ? 1 : t)) * p.tscale;
    Frame f;

    // mão esquerda
    if (p.nk > 0) {
        int i = 0;
        while (i + 1 < p.nk && p.k[i + 1].t <= tau) i++;
        const detail::Key& a = p.k[i];
        if (i + 1 >= p.nk || tau >= p.k[i + 1].t) {
            f.g = a.p.g;
            f.belt = a.p.belt;
        } else {
            const detail::Key& b = p.k[i + 1];
            const float u = detail::Ease((tau - a.t) / (b.t - a.t));
            f.g = {a.p.g.x + (b.p.g.x - a.p.g.x) * u, a.p.g.y + (b.p.g.y - a.p.g.y) * u + a.arc * std::sin(u * kPi),
                   a.p.g.z + (b.p.g.z - a.p.g.z) * u};
            f.belt = a.p.belt + (b.p.belt - a.p.belt) * u;
        }
    }
    // arma
    if (p.ng > 0) {
        int i = 0;
        while (i + 1 < p.ng && p.gk[i + 1].t <= tau) i++;
        const detail::GK& a = p.gk[i];
        if (i + 1 >= p.ng || tau >= p.gk[i + 1].t) {
            f.pitch = a.pitch; f.roll = a.roll; f.kick = a.kick;
        } else {
            const detail::GK& b = p.gk[i + 1];
            const float u = detail::Ease((tau - a.t) / (b.t - a.t));
            f.pitch = a.pitch + (b.pitch - a.pitch) * u;
            f.roll = a.roll + (b.roll - a.roll) * u;
            f.kick = {a.kick.x + (b.kick.x - a.kick.x) * u, a.kick.y + (b.kick.y - a.kick.y) * u,
                      a.kick.z + (b.kick.z - a.kick.z) * u};
        }
    }
    // props
    if (p.oldMag.has(tau)) f.prop = kPropOldMag;
    else if (p.newMag.has(tau)) f.prop = (s.kind == kRevolver) ? kPropLoader : kPropNewMag;
    else {
        for (int i = 0; i < p.nShell; i++)
            if (p.shell[i].has(tau)) { f.prop = kPropShell; break; }
    }
    f.hideMag = p.hide.has(tau);
    return f;
}

// Eventos entre os progressos t0 (exclusive) e t1 (inclusive). nShells recebe quantos cartuchos entraram.
inline int Events(const Spec& s, float t0, float t1, bool empty, int shells, int* nShells = nullptr) {
    detail::Plan p;
    detail::Build(s, empty, shells, p);
    const float a = t0 * p.tscale, b = t1 * p.tscale;
    auto in = [&](float e) { return e >= 0 && e > a && e <= b; };
    int m = 0, n = 0;
    if (in(p.evOut)) m |= kEvOut;
    if (in(p.evIn)) m |= kEvIn;
    if (in(p.evDump)) m |= kEvDump;
    for (int i = 0; i < p.nRack; i++)
        if (in(p.evRack[i])) m |= kEvRack;
    for (int i = 0; i < p.nShell; i++)
        if (in(p.evShell[i])) { m |= kEvShell; n++; }
    if (nShells) *nShells = n;
    return m;
}

}  // namespace RA
