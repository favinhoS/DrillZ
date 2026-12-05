// Teste sem janela: soldados/polícia, viaturas, itens do chão, airdrop e save.
#include <cmath>
#include <cstdio>

#include "enemies.hpp"
#include "map_sf.hpp"
#include "save.hpp"
#include "vehicle.hpp"
#include "weapons.hpp"
#include "world.hpp"
#include "zombies.hpp"

int main() {
    MapSF map;
    if (!map.Load("assets/map_sf")) { printf("FALHA mapa\n"); return 1; }
    CarSystem cars; cars.Load("assets/cars");
    WeaponSystem w; w.Init();
    ZombieSystem zs; zs.Load("assets", map);
    EnemySystem es;
    if (!es.Load("assets/player", map, &zs.nav(), &w)) { printf("FALHA inimigos\n"); return 1; }
    float sx, sz; map.FindNear(map.house.x, map.house.z, .8f, 60.f, sx, sz);
    float cx, cz;
    for (const auto& p : map.policeCars) if (map.FindNear(p.x, p.z, 2.6f, 12.f, cx, cz)) cars.Spawn(1, cx, cz, 0.f, map);
    printf("viaturas paradas: %d\n", cars.Count());

    int hurts = 0; float dmg = 0; int headHits = 0, kills = 0; int toasts = 0;
    es.onHurt = [&](float d, bool h) { hurts++; dmg += d; headHits += h; };
    es.onKill = [&]() { kills++; };
    es.onToast = [&](const std::string&) { toasts++; };
    es.SetActive(true);
    PlayerView pv; pv.x = sx; pv.y = map.HeightAt(sx, sz); pv.z = sz; pv.eyeY = pv.y + 1.6f;
    const float dt = 1.f / 60;
    es.SetPlayer(pv);
    es.Update(dt, &cars);
    int alive = 0; for (auto& e : es.enemies()) if (!e.dead) alive++;
    printf("inimigos vivos no inicio: %d (esperado 18)\n", alive);

    // coloca o jogador a ~15 m de um soldado (primeiro ponto livre com linha de visão) e dá um tiro para chamar atenção
    {
        const EnemySystem::Enemy* e0 = nullptr;
        for (auto& e : es.enemies()) if (!e.dead) { e0 = &e; break; }
        float ex = e0->x, ez = e0->z;
        for (int a = 0; a < 24; a++) {
            float ang = a * 0.2618f, qx = ex + std::cos(ang) * 15, qz = ez + std::sin(ang) * 15;
            if (!map.IsFree(qx, qz, 1.f)) continue;
            bool clear = true;
            for (int s = 1; s < 60; s++) { float u = s / 60.f; if (map.PointInBox(ex + (qx - ex) * u, map.HeightAt(ex, ez) + 1.5f, ez + (qz - ez) * u)) { clear = false; break; } }
            if (clear) { sx = qx; sz = qz; break; }
        }
        pv.x = sx; pv.z = sz; pv.y = map.HeightAt(sx, sz); pv.eyeY = pv.y + 1.6f;
        es.SetPlayer(pv);
        es.Hear(sx, sz, 0.f);
    }
    // fica parado 60 s: eles têm que perceber, atirar e machucar
    float minD = 1e9; int chasing = 0, maxChase = 0;
    for (int i = 0; i < 60 * 60; i++) {
        pv.x = sx; pv.z = sz; es.SetPlayer(pv);
        es.Update(dt, &cars);
        if (i % 60 == 0) { chasing = 0; for (auto& e : es.enemies()) if (!e.dead && e.chase) chasing++; maxChase = std::max(maxChase, chasing); }
    }
    for (auto& e : es.enemies()) if (!e.dead) minD = std::fmin(minD, std::hypot(e.x - sx, e.z - sz));
    printf("60 s parado: tiros que acertaram %d (dano %.0f, na cabeca %d) | maximo perseguindo %d | mais perto %.0f m\n", hurts, dmg, headHits, maxChase, minD);

    // tiro do jogador mata um soldado (head x2)
    const EnemySystem::Enemy* t = nullptr;
    for (auto& e : es.enemies()) if (!e.dead) { t = &e; break; }
    if (t) {
        float gy = map.HeightAt(t->x, t->z);
        int id = t->id;
        for (int i = 0; i < 30 && kills == 0; i++) {
            const EnemySystem::Enemy* q = nullptr;
            for (auto& e : es.enemies()) if (e.id == id && !e.dead) q = &e;
            if (!q) break;
            es.BulletHit({q->x, gy + 1.7f, q->z}, {0, 0, -1}, 1.f);
        }
        printf("morte por tiros na cabeca: %d | dinheiro $%d | kills %d\n", kills, es.cash, es.kills);
    }
    // 3 mortes => despacha viatura
    int k0 = es.kills;
    for (auto& e : es.enemies()) {
        if (es.kills >= 3) break;
        if (e.dead) continue;
        float gy = map.HeightAt(e.x, e.z);
        for (int i = 0; i < 40; i++) es.BulletHit({e.x, gy + 1.7f, e.z}, {0, 0, -1}, 5.f);
    }
    es.Update(dt, &cars);
    printf("kills %d -> %d | viaturas despachadas %zu (avisos %d)\n", k0, es.kills, es.pcars().size(), toasts);
    {   // leva o jogador a ~110 m da viatura despachada, em ponto livre
        const Car& c0 = cars.At(es.pcars()[0].car);
        for (int a = 0; a < 36; a++) {
            float ang = a * 0.1745f, qx = c0.x + std::cos(ang) * 110, qz = c0.z + std::sin(ang) * 110;
            if (map.IsFree(qx, qz, 1.f)) { sx = qx; sz = qz; break; }
        }
        pv.x = sx; pv.z = sz; pv.y = map.HeightAt(sx, sz);
    }
    float d0 = 1e9; if (!es.pcars().empty()) { const Car& c = cars.At(es.pcars()[0].car); d0 = std::hypot(c.x - sx, c.z - sz); }
    int crew0 = (int)es.enemies().size();
    for (int i = 0; i < 60 * 95; i++) { pv.x = sx; pv.z = sz; es.SetPlayer(pv); es.Update(dt, &cars); if (es.pcars().size() && es.pcars()[0].state == 2) break; }
    for (int i = 0; i < 10; i++) { pv.x = sx; pv.z = sz; es.SetPlayer(pv); es.Update(dt, &cars); }  // a tripulação desce no quadro seguinte
    float d1 = 1e9; int st = -1; bool crew = false; if (!es.pcars().empty()) { const Car& c = cars.At(es.pcars()[0].car); d1 = std::hypot(c.x - sx, c.z - sz); st = es.pcars()[0].state; crew = es.pcars()[0].crew; }
    printf("viatura: distancia %.0f -> %.0f m | estado %d (2 = chegou) | tripulacao saiu: %d | inimigos %d -> %zu\n", d0, d1, st, crew, crew0, es.enemies().size());

    // desenho sem NaN
    Camera3D cam{}; es.Draw(0.f);
    printf("Draw dos inimigos ok\n");

    // itens e airdrop
    WorldItems wi; wi.Init(map, &w);
    int gotW = 0, gotKit = 0, gotFlare = 0;
    wi.onWeapon = [&](const std::string&) { gotW++; }; wi.onKit = [&]() { gotKit++; }; wi.onFlare = [&]() { gotFlare++; };
    int n = 0; for (auto& p : wi.picks()) n++;
    for (auto& p : wi.picks()) wi.Update(dt, p.x, p.z, false);
    printf("itens no chao: %d | pegos ao passar por cima: armas %d, kits %d, sinalizador %d\n", n, gotW, gotKit, gotFlare);
    bool thrown = wi.ThrowFlare({sx, 2, sz}, {0, .3f, -1});
    for (int i = 0; i < 60 * 12 && !wi.crate(); i++) wi.Update(dt, sx, sz, false);
    bool dropped = wi.crate() != nullptr;
    for (int i = 0; i < 60 * 40 && wi.crate() && wi.crate()->state != 1; i++) wi.Update(dt, sx, sz, false);
    bool ready = wi.crate() && wi.crate()->state == 1;
    CrateLoot L; bool opened = false;
    if (ready) { wi.Update(dt, wi.crate()->x, wi.crate()->z, false); opened = wi.CrateReady(wi.crate()->x, wi.crate()->z) && wi.OpenCrate(L); }
    printf("airdrop: lancou %d, caixa apareceu %d, pousou %d, abriu %d (tipo %d, armas novas %d, colete %d)\n", thrown, dropped, ready, opened, L.type, L.newWeapons, L.armor);

    // save
    SaveData sd; sd.mode = 1; sd.hp = 77; sd.pts = 1234; sd.kits = 3; sd.weapons.push_back({"ak", 12, 50}); sd.weapons.push_back({"pist", 5, 20});
    SaveGame("/tmp/drillz_test_save.txt", sd);
    SaveData ld = LoadGame("/tmp/drillz_test_save.txt");
    printf("save/load: valido %d, modo %d, hp %.0f, pts %d, kits %d, armas %zu (%s %d/%d)\n", ld.valid, ld.mode, ld.hp, ld.pts, ld.kits, ld.weapons.size(), ld.weapons[0].key.c_str(), ld.weapons[0].cur, ld.weapons[0].res);
    return 0;
}
