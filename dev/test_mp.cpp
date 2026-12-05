// Teste sem janela do co-op: host e cliente no mesmo processo, conversando por TCP em 127.0.0.1.
#include <cmath>
#include <cstdio>

#include "map_sf.hpp"
#include "mp.hpp"
#include "zombies.hpp"

int main() {
    MapSF map;
    if (!map.Load("assets/map_sf")) { printf("FALHA mapa\n"); return 1; }
    ZombieSystem zh, zc;
    zh.Load("assets", map); zc.Load("assets", map);
    MpSystem host, cli;
    if (!host.Load("assets/player", map) || !cli.Load("assets/player", map)) { printf("FALHA personagem\n"); return 1; }
    const int port = 17777;
    if (!host.StartHost(port, "Host")) { printf("FALHA ao hospedar\n"); return 1; }
    if (!cli.StartJoin("127.0.0.1", port, "Amigo")) { printf("FALHA ao entrar\n"); return 1; }

    float hx, hz, cx, cz;
    map.FindNear(map.house.x, map.house.z, .8f, 60.f, hx, hz);
    map.FindNear(map.house.x + 40, map.house.z + 40, .8f, 60.f, cx, cz);
    int hostHurt = 0, cliHurt = 0, bile = 0;
    zh.onHurt = [&](float, float, float) { hostHurt++; };
    cli.onHurt = [&](float, float, float) { cliHurt++; };
    cli.onBile = [&](float) { bile++; };
    zc.onHurt = nullptr;
    LocalState hs, cs;
    hs.x = hx; hs.y = map.HeightAt(hx, hz); hs.z = hz; hs.yaw = 0.5f;
    cs.x = cx; cs.y = map.HeightAt(cx, cz); cs.z = cz; cs.yaw = 1.5f; cs.speed = 4.f;
    const float dt = 1.f / 60;
    for (int i = 0; i < 60 * 3; i++) {
        zh.SetTarget(hx, hz, false);
        zc.SetTarget(cx, cz, false);
        host.Update(dt, zh, hs); cli.Update(dt, zc, cs);
        zh.Update(dt, nullptr); zc.Update(dt, nullptr);
    }
    printf("host: %s | cliente: %s (id %d)\n", host.status().c_str(), cli.status().c_str(), cli.myId());
    bool seesHost = false, hostSeesCli = false;
    for (auto& r : cli.remotes()) if (r.id == 0) seesHost = std::fabs(r.nx - hx) < .1f && std::fabs(r.nz - hz) < .1f;
    for (auto& r : host.remotes()) if (r.id == 1) hostSeesCli = std::fabs(r.nx - cx) < .1f && std::fabs(r.nz - cz) < .1f;
    printf("cliente enxerga o host na posicao certa: %d | host enxerga o cliente: %d (nome %s)\n", seesHost, hostSeesCli, host.remotes().empty() ? "-" : host.remotes()[0].name.c_str());

    // onda 1 (5 s de contagem + 6 s): zumbis nascem no host e aparecem no cliente
    for (int i = 0; i < 60 * 12 && zh.wave == 0; i++) { zh.SetTarget(hx, hz, false); zc.SetTarget(cx, cz, false); host.Update(dt, zh, hs); cli.Update(dt, zc, cs); zh.Update(dt, nullptr); zc.Update(dt, nullptr); }
    for (int i = 0; i < 30; i++) { host.Update(dt, zh, hs); cli.Update(dt, zc, cs); zh.Update(dt, nullptr); zc.Update(dt, nullptr); }
    printf("onda no host %d, no cliente %d | zumbis host %zu, cliente %zu (esperado 9 = 5+1*4)\n", zh.wave, zc.wave, zh.zombies().size(), zc.zombies().size());
    float maxErr = 0;
    for (auto& a : zh.zombies()) for (auto& b : zc.zombies()) if (a.id == b.id) maxErr = std::fmax(maxErr, std::hypot(a.x - b.nx, a.z - b.nz));
    printf("erro maximo de posicao dos zumbis (host x cliente): %.2f m\n", maxErr);

    // 40 s de perseguição: os dois jogadores são alvos; o cliente leva dano pela rede
    for (int i = 0; i < 60 * 40; i++) {
        zh.SetTarget(hx, hz, false); zc.SetTarget(cx, cz, false);
        host.Update(dt, zh, hs); cli.Update(dt, zc, cs); zh.Update(dt, nullptr); zc.Update(dt, nullptr);
    }
    printf("dano no host: %d golpes | no cliente (via rede): %d golpes | bile recebida: %d\n", hostHurt, cliHurt, bile);

    // acerto do cliente: tiro na cabeça de um zumbi vivo vai para o host
    const Zombie* t = nullptr;
    for (auto& z : zc.zombies()) if (!z.d) { t = &z; break; }
    int id = t ? t->id : -1, kills0 = zh.kills;
    if (t) {
        float gy = map.HeightAt(t->x, t->z);
        for (int k = 0; k < 6 && zh.kills == kills0; k++) {
            const Zombie* q = nullptr;
            for (auto& z : zc.zombies()) if (z.id == id && !z.d) q = &z;
            if (!q) break;
            zc.BulletHit({q->x, gy + 1.8f, q->z}, 1.f);
            for (int i = 0; i < 6; i++) { host.Update(dt, zh, hs); cli.Update(dt, zc, cs); zh.Update(dt, nullptr); zc.Update(dt, nullptr); }
        }
    }
    for (int i = 0; i < 30; i++) { host.Update(dt, zh, hs); cli.Update(dt, zc, cs); zh.Update(dt, nullptr); zc.Update(dt, nullptr); }
    printf("tiro do cliente: host contou %d morte(s) (antes %d) | zumbi %d no cliente: %s\n", zh.kills, kills0, id, [&]() { for (auto& z : zc.zombies()) if (z.id == id) return z.d ? "morto" : "vivo"; return "removido"; }());

    host.Draw(); cli.Draw();
    printf("Draw dos jogadores remotos ok\n");

    // cliente cai: o host percebe
    cli.Stop();
    for (int i = 0; i < 30; i++) host.Update(dt, zh, hs);
    printf("depois do cliente sair: host tem %d jogador(es)\n", host.peers());
    return 0;
}
