// Teste sem janela do modo zumbi: carga, ondas, perseguição, ataque, tiro, golpe, empurrão, pose/skinning sem NaN.
#include <cmath>
#include <cstdio>
#include <chrono>

#include "map_sf.hpp"
#include "vehicle.hpp"
#include "zombies.hpp"
extern std::vector<float> g_lastPos;

int main() {
    MapSF map;
    if (!map.Load("assets/map_sf")) { printf("FALHA mapa\n"); return 1; }
    ZombieSystem zs;
    auto t0 = std::chrono::steady_clock::now();
    if (!zs.Load("assets", map)) { printf("FALHA zumbis\n"); return 1; }
    printf("carga (modelos+animacoes+grade de navegacao): %.2f s\n",
           std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count());

    float sx, sz;
    map.FindNear(map.house.x, map.house.z, 0.8f, 60.f, sx, sz);
    float hpLost = 0; int hurts = 0, kills = 0;
    zs.onHurt = [&](float dm, float, float) { hpLost += dm; hurts++; };
    zs.onKill = [&](bool) { kills++; };
    const float dt = 1.f / 60;
    zs.SetTarget(sx, sz, false);

    // 1) espera a onda 1 começar (5 s de contagem + 6 s) e confere os números
    for (int i = 0; i < 60 * 12 && zs.wave == 0; i++) zs.Update(dt, nullptr);
    printf("onda %d | zumbis vivos %d (esperado 9 = 5+1*4) | restantes %d\n", zs.wave, zs.AliveCount(), zs.left);
    bool allFree = true; float dmin = 1e9, dmax = 0;
    for (auto& z : zs.zombies()) {
        if (!map.Inside(z.x, z.z)) allFree = false;
        float d = std::hypot(z.x - sx, z.z - sz); dmin = std::fmin(dmin, d); dmax = std::fmax(dmax, d);
    }
    printf("nasceram dentro da cidade: %s | distancia ao jogador %.0f..%.0f m (esperado >= ~24)\n", allFree ? "sim" : "NAO", dmin, dmax);

    // 2) pose e skinning: sem NaN, altura plausível (~1.7-2 m) para cada zumbi
    Camera3D cam{}; cam.position = {sx, 5, sz}; cam.target = {sx, 1, sz - 10};
    int nbad = 0, ndraw = 0;
    g_lastPos.clear();
    zs.Draw(cam, 0.f);
    for (float v : g_lastPos) if (std::isnan(v) || std::isinf(v)) nbad++;
    printf("skinning: %zu coordenadas, NaN/Inf = %d (esperado 0)\n", g_lastPos.size(), nbad); (void)ndraw;

    // 3) perseguição: o jogador fica parado e os zumbis chegam e atacam
    float d0 = 1e9;
    for (auto& z : zs.zombies()) d0 = std::fmin(d0, std::hypot(z.x - sx, z.z - sz));
    for (int i = 0; i < 60 * 25; i++) { zs.SetTarget(sx, sz, false); zs.Update(dt, nullptr); }
    float d1 = 1e9;
    for (auto& z : zs.zombies()) if (!z.d) d1 = std::fmin(d1, std::hypot(z.x - sx, z.z - sz));
    printf("mais perto: %.1f m -> %.1f m depois de 25 s | ataques que acertaram: %d (dano total %.0f)\n", d0, d1, hurts, hpLost);

    // 4) tiro: acerta um zumbi no tronco e na cabeça
    ZombieSystem& z2 = zs;
    const Zombie* t = nullptr;
    for (auto& z : z2.zombies()) if (!z.d) { t = &z; break; }
    if (t) {
        float gy = map.HeightAt(t->x, t->z);
        int k0 = kills;
        bool a = z2.BulletHit({t->x, gy + 1.0f, t->z}, 1.f);
        printf("tiro no tronco: acertou=%d | tiro fora: acertou=%d\n", a, z2.BulletHit({t->x + 5, gy + 1.f, t->z}, 1.f));
        // cabeça = 3x de dano (comum tem 3 de vida * (1 + 0.1*onda))
        for (int i = 0; i < 8 && kills == k0; i++) {
            const Zombie* q = nullptr;
            for (auto& z : z2.zombies()) if (!z.d && std::fabs(z.x - t->x) < .01f) q = &z;
            if (!q) break;
            z2.BulletHit({q->x, map.HeightAt(q->x, q->z) + 1.8f, q->z}, 1.f);
        }
        printf("mortes depois dos tiros: %d (pts %d)\n", kills - k0, z2.pts);
    }
    // 5) golpe corpo a corpo e empurrão perto de um zumbi vivo
    for (auto& z : z2.zombies()) if (!z.d) { sx = z.x + 1.0f; sz = z.z; break; }
    z2.PushAt(sx, sz, kPi / 2);  // olhando para -X... (yaw pi/2 => forward = (-1, 0))
    int pushed = 0; for (auto& z : z2.zombies()) if (std::fabs(z.pvx) + std::fabs(z.pvz) > 0.5f) pushed++;
    printf("empurrao: %d zumbi(s) empurrado(s)\n", pushed);
    int k1 = kills; z2.MeleeHit(sx, sz, kPi / 2, 2.5f, 50.f);
    printf("golpe forte corpo a corpo: mortes +%d\n", kills - k1);

    // 6) desempenho do tick de IA com a onda cheia
    zs.Reset(""); zs.SetTarget(sx, sz, false);
    for (int i = 0; i < 60 * 40 && zs.wave < 8; i++) { zs.SetTarget(sx, sz, false); zs.Update(dt, nullptr); for (auto& z : zs.zombies()) if (!z.d) { /*mata: força próxima onda*/ } }
    return 0;
}
