// Drill Z (C++ / raylib) - modos Zumbis e Soldados/Policia + loja + airdrop + minimapa + save + audio.
//
// PC:      WASD mover | Shift correr rápido | mouse câmera | botão esquerdo (ou F) atirar | botão direito mirar
//          R recarregar | 1..9 ou roda do mouse trocar de arma | Espaço pular (no carro: freio de mão)
//          C agachar | E entrar/sair do carro | K animação de morte | F5 todas as armas (teste)
//          Q empurrar | H kit médico | G jogar sinalizador (airdrop) | B loja (perto da delegacia/armaria) | E abre a caixa
//          R/Espaço/E reinicia depois de morrer
//          F1 colisões | F2 marcadores | F3 câmera livre | Esc sai
// Celular: joystick (esquerda), arrastar na direita = câmera, botões na tela (FOGO, PULAR, ENTRAR, AGACHAR,
//          RECARR, TROCAR, MIRAR, CORRER). O modo toque liga sozinho no Android; no PC use --touch para ver a interface.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

#include "audio.hpp"
#include "enemies.hpp"
#include "fileio.hpp"
#include "input.hpp"
#include "mp.hpp"
#include "map_sf.hpp"
#include "player.hpp"
#include "save.hpp"
#include "tpcam.hpp"
#include "ui.hpp"
#include "world.hpp"
#include "raylib.h"
#include "rlgl.h"
#include "vehicle.hpp"
#include "weapons.hpp"
#include "zombies.hpp"

// Mostra o erro na tela (e no log) em vez de fechar o app sem explicar - útil no celular, onde não há console.
static int ShowFatal(const std::string& msg) {
    TraceLog(LOG_ERROR, "FATAL: %s", msg.c_str());
    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(Color{20, 0, 0, 255});
        int W = GetScreenWidth(), H = GetScreenHeight();
        int fs = H / 22 < 18 ? 18 : H / 22;
        DrawText("Drill Z - erro ao iniciar", 20, 20, fs + 6, Color{255, 90, 90, 255});
        // quebra o texto em linhas de ~W/(fs*0.55) caracteres
        size_t per = (size_t)((W - 40) / (fs * 0.55f));
        if (per < 20) per = 20;
        int y = 30 + fs * 2;
        for (size_t i = 0; i < msg.size(); i += per) {
            DrawText(msg.substr(i, per).c_str(), 20, y, fs, WHITE);
            y += fs + 6;
        }
        DrawText("Tire um print desta tela e envie.", 20, H - fs * 2, fs, Color{255, 200, 80, 255});
        EndDrawing();
    }
    CloseWindow();
    return 1;
}

static void DrawCrosshair(bool hit, float spread) {
    int cx = GetScreenWidth() / 2, cy = GetScreenHeight() / 2;
    int gap = 6 + (int)(spread * 120), len = 9;
    Color c = hit ? Color{255, 60, 60, 255} : Color{255, 255, 255, 220};
    DrawRectangle(cx - gap - len, cy - 1, len, 2, c);
    DrawRectangle(cx + gap, cy - 1, len, 2, c);
    DrawRectangle(cx - 1, cy - gap - len, 2, len, c);
    DrawRectangle(cx - 1, cy + gap, 2, len, c);
}

int main(int argc, char** argv) {
    bool touchMode = false;
    int autoCmd = 0;                       // --host (4) ou --join IP (5): entra direto no co-op
    std::string joinAddr = "127.0.0.1";
#if defined(PLATFORM_ANDROID)
    touchMode = true;
#endif
    std::string root = "assets";
    for (int i = 1; i < argc; i++) {
        if (std::strcmp(argv[i], "--touch") == 0) touchMode = true;
        else if (std::strcmp(argv[i], "--host") == 0) autoCmd = 4;
        else if (std::strcmp(argv[i], "--join") == 0 && i + 1 < argc) { autoCmd = 5; joinAddr = argv[++i]; }
        else root = argv[i];
    }

    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 720, "Drill Z (C++)");
    SetTargetFPS(60);
    rlSetClipPlanes(0.2, 2500.0);

#if !defined(PLATFORM_ANDROID)
    // No PC: se "assets" não está na pasta atual, procura ao lado do executável.
    // No Android os assets ficam dentro do APK e "assets" já é o caminho certo.
    if (!AssetExists(root + "/map_sf/meta.txt")) root = std::string(GetApplicationDirectory()) + "assets";
#endif

    MapSF map;
    if (!map.Load(root + "/map_sf")) {
        return ShowFatal(std::string("Falha ao carregar o mapa (map_sf).") + " Pasta de assets: " + root);
    }
    Player player;
    if (!player.Load(root + "/player")) {
        return ShowFatal(std::string("Falha ao carregar o player.") + " Pasta de assets: " + root);
    }
    CarSystem cars;
    if (!cars.Load(root + "/cars")) {
        return ShowFatal(std::string("Falha ao carregar os carros.") + " Pasta de assets: " + root);
    }
    WeaponSystem weapons;
    weapons.Init();
    ZombieSystem zombies;
    if (!zombies.Load(root, map)) {
        return ShowFatal(std::string("Falha ao carregar os zumbis.") + " Pasta de assets: " + root);
    }

    float sx = map.house.x, sz = map.house.z;
    if (!map.FindNear(map.house.x, map.house.z, 0.8f, 60.0f, sx, sz)) { sx = map.house.x; sz = map.house.z; }
    player.Spawn(map, sx, sz, 0.0f);

    // um carro civil perto do player e uma viatura em cada ponto de viatura do mapa
    {
        float cx, cz;
        if (map.FindNear(sx + 8, sz + 2, 2.6f, 40.0f, cx, cz)) cars.Spawn(0, cx, cz, 0.0f, map);
        for (const auto& p : map.policeCars)
            if (map.FindNear(p.x, p.z, 2.6f, 12.0f, cx, cz)) cars.Spawn(1, cx, cz, 0.0f, map);
        // 12 carros civis parados pelas ruas (igual ao HTML: SF.road1 + distância mínima de 28 m entre carros)
        for (int n = 0; n < 12; n++) {
            for (int t = 0; t < 300; t++) {
                float qx = GetRandomValue(-2160, 2160) / 10.0f, qz = GetRandomValue(-3120, 3120) / 10.0f;
                if (!map.OnRoad(qx, qz) || !map.IsFree(qx, qz, 3.6f)) continue;
                bool ok = true;
                for (int k = 0; k < cars.Count() && ok; k++)
                    if (std::hypot(cars.At(k).x - qx, cars.At(k).z - qz) < 28.0f) ok = false;
                if (!ok) continue;
                cars.Spawn(0, qx, qz, GetRandomValue(0, 628) / 100.0f, map);
                break;
            }
        }
    }

    InputSystem input(touchMode);
    Camera3D cam{};
    cam.up = {0, 1, 0};
    cam.fovy = TpCamera::kBaseFov;
    cam.projection = CAMERA_PERSPECTIVE;
    EnemySystem enemies;
    if (!enemies.Load(root + "/player", map, &zombies.nav(), &weapons)) {
        return ShowFatal(std::string("Falha ao carregar os inimigos.") + " Pasta de assets: " + root);
    }
    WorldItems world;
    world.Init(map, &weapons);
    Minimap minimap;
    minimap.Build(map);
    GameAudio audio;
    audio.Init();
    ShopUI shop;
    MpSystem mp;
    if (!mp.Load(root + "/player", map)) TraceLog(LOG_WARNING, "Co-op: nao foi possivel carregar o personagem dos aliados.");
    const std::string savePath = DefaultSavePath();
    // roupas personalizadas: catálogo + última escolha salva
    const std::string outfitPath = savePath + ".roupa";
    OutfitState outfit;
    if (player.character().LoadOutfits(root + "/pack/outfit.bin")) {
        outfit = LoadOutfitState(outfitPath, player.character().Outfits());
        player.character().Dress(outfit);
    }
    bool inOutfit = false;
    float outScroll = 0, outYaw = 0.35f;
    const bool hasSave = LoadGame(savePath).valid;

    float camYaw = 0.0f, camPitch = 0.0f;            // rotação da câmera a pé; camPitch > 0 = olhando para cima (como o P.pitch do JS)
    float camYawS = 0.0f, orbY = 0.0f, orbP = 0.0f;  // câmera de perseguição (no carro)
    float adsK = 0.0f;                               // 0..1 suavizado da mira
    TpCamera tpc;                                    // câmera 3ª pessoa por cima do ombro (porte do tpPose() do HTML)
    bool tpInit = false;                             // false = a câmera a pé precisa de Reset (vem do menu / carro / câmera livre)
    bool freeCam = false, showBoxes = false, showMarkers = false;
    int myCar = -1;
    float doorTimer = 0;
    int doorCar = -1, doorSide = 0;
    std::string toast;
    float toastT = 0;
    bool haveHeld = false;    // arma na mão visível (câmera a pé com o corpo à vista)
    bool armedHud = false;    // a pé com arma: mostra mira, munição, fôlego (mesmo com a câmera colada na parede / na luneta)
    bool hideSelf = false;    // câmera colada em parede/chão ou na luneta: o JS esconde o personagem
    M4 heldM = M4Identity();

    // ---------- estado do jogador, modos, loja e save ----------
    int mode = 0;  // 0 zumbis, 1 soldados/polícia
    bool inMenu = true;
    float hp = 100.0f, ar = 0.0f, hm = 0.0f, healT = 0.0f, dmgFlash = 0.0f, deadT = 0.0f, pushT = 0.0f, pushCD = 0.0f, saveT = 0.0f, lastHM = 0.0f;
    int kits = 1, flares = 0;
    bool pushHit = false;
    constexpr float kPushDur = 0.5f;  // PUSH_DUR do JS
    auto wallet = [&]() -> int { return mode == 0 ? zombies.pts : enemies.cash; };
    auto say = [&](const std::string& s, float t = 2.5f) { toast = s; toastT = t; };
    auto hurt = [&](float n, bool head, float hdx = 0, float hdz = 0) {
        if (player.dead || hp <= 0) return;
        float d = n;
        if (head) { d *= 1.5f; if (hm > 0) { float a = std::fmin(hm, d * 0.7f); hm -= a; d -= a; } }
        else if (ar > 0) { float a = std::fmin(ar, d * 0.6f); ar -= a; d -= a; }
        d = std::fmax(1.0f, std::round(d));
        hp -= d;
        dmgFlash = 1.0f;
        healT = 0;
        audio.Play(GameAudio::kHurt, 0.7f);
        {  // reação ao golpe (Euphoria-like): sem direção conhecida (garra de zumbi), vem pela frente com um desvio
            HR::HitIn hi;
            if (hdx != 0 || hdz != 0) { hi.dx = hdx; hi.dz = hdz; }
            else { float a = ((float)GetRandomValue(-80, 80)) / 100.0f; hi.dx = std::sin(player.yaw + a); hi.dz = std::cos(player.yaw + a); }
            hi.h01 = head ? 0.9f : 0.45f + 0.3f * (float)GetRandomValue(0, 100) / 100.0f;
            hi.lat = ((float)GetRandomValue(-100, 100)) / 500.0f;
            hi.dmg = std::fmin(2.0f, n / 8.0f);
            hi.lethal = hp <= 0;
            hi.armed = false;
            player.Hit(hi);
        }
        if (hp <= 0) { hp = 0; player.dead = true; deadT = 0; }
    };
    auto buildSave = [&]() {
        SaveData d;
        d.mode = mode; d.hp = hp; d.ar = ar; d.hm = hm; d.px = player.pos.x; d.pz = player.pos.z;
        d.kits = kits; d.flares = flares; d.pts = zombies.pts; d.cash = enemies.cash;
        d.kills = mode == 0 ? zombies.kills : enemies.kills; d.wave = zombies.wave; d.dmgMul = weapons.dmgMul;
        for (int i = 0; i < weapons.Count(); i++) d.weapons.push_back({weapons.DefAt(i).key, weapons.StateAt(i).cur, weapons.StateAt(i).res});
        return d;
    };
    auto startGame = [&](int m2, const SaveData* sd) {
        mode = m2;
        enemies.SetActive(mode == 1);
        zombies.enabled = (mode == 0);
        zombies.SetClientMode(mp.role() == MpSystem::kClient);
        if (myCar >= 0) { cars.At(myCar).occupied = false; myCar = -1; }
        hp = 100; ar = 0; hm = 0; kits = 1; flares = 0; healT = 0; dmgFlash = 0; deadT = 0; pushT = 0;
        float rx = map.house.x, rz = map.house.z;
        if (sd) { rx = sd->px; rz = sd->pz; }
        float fx2, fz2;
        if (map.FindNear(rx, rz, 0.8f, 60.0f, fx2, fz2)) { rx = fx2; rz = fz2; }
        player.Spawn(map, rx, rz, 0.0f);
        weapons.Reset();
        weapons.dmgMul = 1.0f;
        zombies.Reset("");
        zombies.kills = 0; zombies.pts = 0;
        enemies.Reset();
        world.Reset();
        if (sd) {
            hp = sd->hp; ar = sd->ar; hm = sd->hm; kits = sd->kits; flares = sd->flares; weapons.dmgMul = sd->dmgMul;
            zombies.pts = sd->pts; enemies.cash = sd->cash; zombies.wave = sd->wave; zombies.kills = sd->kills; enemies.kills = sd->kills;
            for (const auto& w : sd->weapons) {
                weapons.Buy(w.key);
                int s = weapons.SlotOf(w.key);
                if (s >= 0) { weapons.StateMut(s).cur = w.cur; weapons.StateMut(s).res = w.res; }
            }
            weapons.Select(0);
        }
        camYaw = 0; camPitch = 0;
        tpInit = false;
        inMenu = false;
        if (!touchMode) DisableCursor();
    };

    zombies.onHurt = [&](float dm, float kx, float kz) {
        hurt(dm, false);
        if (kx != 0 || kz != 0) {
            player.pos.x += kx;
            player.pos.z += kz;
            map.PushOut(player.pos.x, player.pos.z, PlayerCfg::kRadius);
        }
    };
    zombies.onKill = [&](bool) { weapons.AddKillAmmo(); audio.Play(GameAudio::kKill, 0.5f); };
    zombies.onBoom = [&]() { audio.Play(GameAudio::kBoom, 0.8f, 1.0f); };
    enemies.onHurt = [&](float dm, bool head, float dx, float dz) { hurt(dm, head, dx, dz); };
    enemies.onKill = [&]() { weapons.AddKillAmmo(); audio.Play(GameAudio::kKill, 0.5f); };
    enemies.onToast = [&](const std::string& s) { say(s, 3.0f); };
    enemies.onShot = [&](float vol) { audio.Play(GameAudio::kEnemyShot, vol, 0.9f + 0.2f * (float)GetRandomValue(0, 100) / 100.0f); };
    world.onToast = [&](const std::string& s) { say(s, 3.5f); };
    world.onWeapon = [&](const std::string& key) {
        bool nw = weapons.Give(key);
        int di = weapons.IndexOf(key);
        say(std::string(nw ? "Pegou: " : "Municao: ") + (di >= 0 ? kWeapons[di].name : key.c_str()));
        audio.Play(GameAudio::kPickup, 0.5f);
    };
    world.onKit = [&]() { kits++; say("Kit medico (H para usar)"); audio.Play(GameAudio::kPickup, 0.5f); };
    world.onArmor = [&]() { ar = std::fmin(100.0f, ar + 60); say("Colete +60"); audio.Play(GameAudio::kPickup, 0.5f); };
    world.onHelmet = [&]() { hm = 100; say("Capacete"); audio.Play(GameAudio::kPickup, 0.5f); };
    world.onFlare = [&]() { flares++; say("Sinalizador (G para jogar e chamar airdrop)", 3.5f); audio.Play(GameAudio::kPickup, 0.5f); };
    mp.onHurt = [&](float dm, float kx, float kz) {
        hurt(dm, false);
        if (kx != 0 || kz != 0) { player.pos.x += kx; player.pos.z += kz; map.PushOut(player.pos.x, player.pos.z, PlayerCfg::kRadius); }
    };
    mp.onBile = [&](float t) { zombies.AddBile(t); };
    mp.onToast = [&](const std::string& s) { say(s, 3.0f); };
    shop.onBuy = [&](bool ok) { audio.Play(ok ? GameAudio::kPickup : GameAudio::kHit, 0.5f); };
    weapons.onReloadEvent = [&](int ev) {  // sons da recarga (sintetizados: estalo, raspão, clack metálico)
        if (ev == RA::kEvOut) audio.Play(GameAudio::kSwish, 0.35f, 1.3f);
        else if (ev == RA::kEvIn) audio.Play(GameAudio::kHit, 0.45f, 0.55f);
        else if (ev == RA::kEvRack) { audio.Play(GameAudio::kHit, 0.45f, 1.5f); audio.Play(GameAudio::kSwish, 0.25f, 1.6f); }
        else if (ev == RA::kEvShell) audio.Play(GameAudio::kHit, 0.3f, 0.9f);
        else if (ev == RA::kEvDump) audio.Play(GameAudio::kPickup, 0.25f, 0.6f);
    };
    weapons.onMelee = [&](const V3&, const V3& fwd, float range, float dmg) {
        float yaw = std::atan2(-fwd.x, -fwd.z);
        zombies.MeleeHit(player.pos.x, player.pos.z, yaw, range, dmg);
        enemies.MeleeHit(player.pos.x, player.pos.z, yaw, range, dmg);
    };
    EnemyHitFn enemyHit = [&](const V3& p, const V3& d, float dmg) { return zombies.BulletHit(p, dmg) || enemies.BulletHit(p, d, dmg); };

    // lojas: estação (delegacia) e armaria
    auto addAmmoAll = [&]() { for (int i = 0; i < weapons.Count(); i++) { auto& s = weapons.StateMut(i); s.res = std::max(s.res, kWeapons[s.def].mag * 6); } };
    auto buildStation = [&]() {
        std::vector<ShopItem> v;
        v.push_back({"Municao completa", "Reserva cheia em todas as armas", 550, true, [&]() { addAmmoAll(); say("Municao reabastecida"); }});
        v.push_back({"Vida + colete", "Cura total e colete cheio", 700, true, [&]() { hp = 100; ar = 100; say("Vida e colete cheios"); }});
        v.push_back({"Kit medico", "Mais um kit (H para usar)", 320, true, [&]() { kits++; say("+1 kit medico"); }});
        v.push_back({"Arma aleatoria", "Uma arma que voce ainda nao tem", 700, true, [&]() {
            std::vector<int> pool;
            for (int i = 0; i < kNumWeapons; i++) if (!weapons.Has(kWeapons[i].key)) pool.push_back(i);
            if (pool.empty()) { say("Voce ja tem todas as armas"); if (mode == 0) zombies.pts += 700; else enemies.cash += 700; return; }
            int i = pool[GetRandomValue(0, (int)pool.size() - 1)];
            weapons.Buy(kWeapons[i].key);
            say(std::string("Nova arma: ") + kWeapons[i].name);
        }});
        bool maxed = weapons.dmgMul >= 1.29f;
        v.push_back({maxed ? "Dano +10% (maximo)" : "Dano +10%", "Todas as armas causam mais dano (ate +30%)", 1200, !maxed, [&]() { weapons.dmgMul = std::fmin(1.3f, weapons.dmgMul + 0.1f); say("Dano aumentado"); }});
        return v;
    };
    auto gsPrice = [&](int p) { return mode == 0 ? std::max(10, (int)std::round(p / 20.0f) * 10) : p; };
    auto buildGun = [&]() {
        struct G { const char* k; const char* n; int p; const char* d; };
        static const G gst[] = {{"pist", "Pistola", 250, "Leve e precisa"}, {"rev", "Revolver", 500, "Dano alto, 6 tiros"}, {"smg", "Submetralhadora", 800, "Cadencia altissima"},
                                {"shot", "Escopeta", 900, "Devastadora de perto"}, {"ak", "AK-47", 1500, "Rifle de assalto"}, {"dmr", "Fuzil DMR", 2200, "Longo alcance"},
                                {"lmg", "Metralhadora", 2800, "Pente de 60 balas"}, {"snip", "Sniper", 3500, "Tiro certeiro com mira"}};
        static const G gsm[] = {{"pan", "Panela", 60, ""}, {"bat", "Taco", 150, ""}, {"knife", "Faca", 180, ""}, {"sword", "Espada", 500, ""}};
        std::vector<ShopItem> v;
        for (const auto& g : gst) {
            std::string k = g.k;
            if (!weapons.Has(k)) v.push_back({g.n, g.d, gsPrice(g.p), true, [&, k]() { weapons.Buy(k); say("Comprou: " + k); }});
            else {
                int ap = gsPrice((int)std::round(g.p * 0.12f / 10.0f) * 10);
                v.push_back({std::string("Municao: ") + g.n, "Completa a reserva (6 pentes)", ap, true, [&, k]() { int s = weapons.SlotOf(k); if (s >= 0) weapons.StateMut(s).res = kWeapons[weapons.StateAt(s).def].mag * 6; say("Municao completa"); }});
            }
        }
        for (const auto& g : gsm) {
            std::string k = g.k;
            bool own = weapons.Has(k);
            v.push_back({own ? std::string("(tem) ") + g.n : std::string(g.n), own ? "Ja esta na mochila" : "Dano corpo a corpo", gsPrice(g.p), !own, [&, k]() { weapons.Buy(k); say("Comprou: " + k); }});
        }
        return v;
    };
    auto nearStation = [&]() { for (const auto& s : map.stations) if (std::hypot(player.pos.x - s.x, player.pos.z - s.z) < 16) return true; return false; };
    auto nearGunShop = [&]() { return std::hypot(player.pos.x - map.shop.x, player.pos.z - map.shop.z) < 14 || std::hypot(player.pos.x + 19.4f, player.pos.z - map.shop.z) < 14; };
    float plPrevX = player.pos.x, plPrevZ = player.pos.z, plSpeed = 0;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        if (inOutfit) {  // tela de roupas: personagem parado à esquerda do centro, interface por cima
            player.Update(dt, InputState{}, 0.0f, map);
            player.yaw = outYaw;
            Camera3D oc{};
            oc.up = {0, 1, 0}; oc.fovy = 40; oc.projection = CAMERA_PERSPECTIVE;
            // o painel cobre a esquerda da tela: desloca a câmera para o personagem ficar no meio da área livre
            const float sw = (float)GetScreenWidth(), shh = (float)GetScreenHeight();
            const float panelFrac = std::fmin(sw * 0.62f, 640.0f) / sw;
            const float halfW = 3.4f * std::tan(20.0f * 3.14159265f / 180.0f) * (sw / shh);
            const float shift = panelFrac * halfW;
            oc.position = {player.pos.x + shift, player.pos.y + 1.25f, player.pos.z - 3.4f};
            oc.target = {player.pos.x + shift, player.pos.y + 0.95f, player.pos.z};
            BeginDrawing();
            ClearBackground(Color{24, 28, 38, 255});
            BeginMode3D(oc);
            DrawCylinder(Vector3{player.pos.x, player.pos.y - 0.03f, player.pos.z}, 1.0f, 1.0f, 0.04f, 32, Color{60, 66, 80, 255});
            player.Draw();
            EndMode3D();
            bool oChanged = false;
            float oSpin = 0;
            bool oDone = OutfitScreenUpdateDraw(player.character().Outfits(), outfit, outScroll, oChanged, oSpin);
            EndDrawing();
            if (oChanged) player.character().Dress(outfit);
            outYaw += oSpin * 0.012f;
            if (oDone) { SaveOutfitState(outfitPath, outfit); inOutfit = false; player.yaw = 0.0f; }
            continue;
        }
        if (inMenu) {
            BeginDrawing();
            int ch = autoCmd ? autoCmd : MenuUpdateDraw(hasSave, joinAddr);
            autoCmd = 0;
            EndDrawing();
            if (ch == 6) { inOutfit = true; outScroll = 0; continue; }
            if (ch >= 1 && ch <= 5) mp.Stop();
            if (ch == 1) startGame(0, nullptr);
            else if (ch == 2) startGame(1, nullptr);
            else if (ch == 3) { SaveData sd = LoadGame(savePath); startGame(sd.mode, &sd); }
            else if (ch == 4) {
                startGame(0, nullptr);
                if (mp.StartHost(MpSystem::kPort, "Host")) say("Co-op: aguardando jogadores na porta " + std::to_string(MpSystem::kPort), 5.0f);
                else say("Nao foi possivel abrir a porta " + std::to_string(MpSystem::kPort), 4.0f);
            } else if (ch == 5) {
                std::string host = joinAddr;
                int port = MpSystem::kPort;
                size_t c = host.find(':');
                if (c != std::string::npos) { port = std::atoi(host.c_str() + c + 1); host = host.substr(0, c); }
                if (mp.StartJoin(host, port, "Jogador")) { startGame(0, nullptr); zombies.SetClientMode(true); say("Conectando ao host...", 3.0f); }
                else { inMenu = true; if (!touchMode) EnableCursor(); TraceLog(LOG_WARNING, "Co-op: falha ao conectar em %s:%d", host.c_str(), port); }
            }
            continue;
        }
        if (IsKeyPressed(KEY_F1)) showBoxes = !showBoxes;
        if (IsKeyPressed(KEY_F2)) showMarkers = !showMarkers;
        if (IsKeyPressed(KEY_F3)) freeCam = !freeCam;  // a câmera livre continua de onde a 3ª pessoa estava

        InputState in;
        input.Poll(in);
        {   // loja aberta: o mundo congela e só a loja recebe entrada
            bool wasOpen = shop.open;
            if (wasOpen) {
                shop.Update(dt);
                if (!shop.open && !touchMode) DisableCursor();
                in = InputState{};
                dt = 0.0001f;
            } else if (in.shop && mp.role() == MpSystem::kClient) {
                say("No co-op so o host usa a loja", 2.5f);
            } else if (in.shop && !freeCam && !player.dead && myCar < 0) {
                if (nearGunShop()) { shop.Open("ARMARIA", buildGun, wallet, mode == 0 ? "pts" : "$"); if (!touchMode) EnableCursor(); }
                else if (nearStation()) { shop.Open("DELEGACIA - SUPRIMENTOS", buildStation, wallet, mode == 0 ? "pts" : "$"); if (!touchMode) EnableCursor(); }
                else say("Chegue perto da delegacia ou da armaria e aperte B", 2.5f);
            }
        }
        plSpeed = std::hypot(player.pos.x - plPrevX, player.pos.z - plPrevZ) / std::fmax(dt, 0.001f);
        plPrevX = player.pos.x; plPrevZ = player.pos.z;

        // ---------- troca de arma / recarga (a pé) ----------
        if (!freeCam && myCar < 0 && !player.dead) {
            if (in.giveAll) { weapons.GiveAll(); toast = "Todas as armas liberadas (teste)"; toastT = 2.0f; }
            if (in.weaponSlot >= 0) weapons.Select(in.weaponSlot);
            if (in.weaponStep > 0) weapons.Next();
            else if (in.weaponStep < 0) weapons.Prev();
            if (in.reload) weapons.StartReload();
        }

        // ---------- morte / reinício ----------
        if (hp <= 0 && !player.dead) player.dead = true;  // (a tecla K alterna player.dead só para testar a animação)
        if (player.dead && hp <= 0) {
            if (!player.dying()) deadT += dt;  // a tela de morte só conta depois que ele cai
            if (myCar >= 0) {  // morreu dirigindo: sai do banco
                Car& c = cars.At(myCar);
                float ox, oz;
                CarSystem::LocalXZ(c, -(c.model->hw + 0.9f), c.model->seat.z, ox, oz);
                player.LeaveSeat(map, ox, oz, c.yaw);
                c.occupied = false;
                myCar = -1;
            }
            if (deadT > 0.7f && (in.reload || in.jump || in.action || in.fireHeld)) {
                startGame(mode, nullptr);
                in = InputState{};
            }
        }
        zombies.SetTarget(player.pos.x, player.pos.z, player.dead || hp <= 0);

        // ---------- empurrão (Q / botão EMPURRAR) ----------
        if (pushCD > 0) pushCD -= dt;
        if (in.push && !freeCam && myCar < 0 && !player.dead && pushT <= 0 && pushCD <= 0) { pushT = kPushDur; pushCD = 1.05f; pushHit = false; }
        if (pushT > 0) {
            if (player.dead || myCar >= 0) pushT = 0;
            else {
                pushT -= dt;
                if (!pushHit && 1.0f - std::fmax(0.0f, pushT) / kPushDur >= 0.4f) {
                    pushHit = true;
                    zombies.PushAt(player.pos.x, player.pos.z, player.yaw);
                }
                if (pushT < 0) pushT = 0;
            }
        }
        if (dmgFlash > 0) dmgFlash = std::fmax(0.0f, dmgFlash - dt * 2.5f);

        // ---------- kit médico, sinalizador, caixa do airdrop ----------
        if (healT > 0) { healT -= dt; if (healT <= 0) { hp = std::fmin(100.0f, hp + 40.0f); audio.Play(GameAudio::kPickup, 0.5f); } }
        if (in.heal && healT <= 0 && kits > 0 && hp < 100 && !player.dead && !freeCam) { healT = 1.6f; kits--; }
        else if (in.heal && kits <= 0) say("Sem kits medicos");
        if (in.throwFlare && !freeCam && !player.dead && myCar < 0) {
            if (flares <= 0) say("Sem sinalizador (procure um no mapa)");
            else {
                V3 d{cam.target.x - cam.position.x, cam.target.y - cam.position.y + 6.0f, cam.target.z - cam.position.z};
                float dl = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
                d = {d.x / dl, d.y / dl, d.z / dl};
                if (world.ThrowFlare({player.pos.x, player.pos.y + 1.5f, player.pos.z}, d)) { flares--; say("Sinalizador lancado! Aguarde o airdrop."); }
                else say("Ja existe um airdrop em andamento");
            }
        }
        if (in.action && !freeCam && !player.dead && myCar < 0 && world.CrateReady(player.pos.x, player.pos.z)) {
            CrateLoot L;
            if (world.OpenCrate(L)) {
                std::vector<int> pool;
                for (int i = 0; i < kNumWeapons; i++) if (!weapons.Has(kWeapons[i].key)) pool.push_back(i);
                std::string got;
                for (int n = 0; n < L.newWeapons && !pool.empty(); n++) {
                    int k = GetRandomValue(0, (int)pool.size() - 1);
                    weapons.Buy(kWeapons[pool[k]].key);
                    got += std::string(got.empty() ? "" : " + ") + kWeapons[pool[k]].name;
                    pool.erase(pool.begin() + k);
                }
                for (int i = 0; i < weapons.Count(); i++) {
                    auto& s = weapons.StateMut(i);
                    int mag = kWeapons[s.def].mag;
                    s.res = std::min(mag * 8, s.res + (int)std::ceil(mag * L.magMul));
                }
                ar = std::fmax(ar, (float)L.armor); hm = std::fmax(hm, (float)L.helmet); kits += L.kits;
                say("Airdrop: " + (got.empty() ? std::string("municao") : got) + " + municao" + (L.armor ? " + colete + capacete" : "") + " + kit", 4.0f);
                audio.Play(GameAudio::kPickup, 0.7f);
                in.action = false;
            }
        }

        // ---------- entrar / sair do carro ----------
        if (in.action && !freeCam && !player.dead) {
            if (myCar < 0) {
                int ci = player.dead ? -1 : cars.Nearest(player.pos.x, player.pos.z, 3.0f);
                if (ci >= 0) {
                    myCar = ci;
                    Car& c = cars.At(ci);
                    c.occupied = true;
                    c.doorGoal[0] = CarSystem::kDoorOpen;  // abre a porta do motorista por um instante
                    doorCar = ci; doorSide = 0; doorTimer = 0.8f;
                    player.EnterSeat();
                    camYawS = camYaw;
                    orbY = orbP = 0;
                }
            } else {
                Car& c = cars.At(myCar);
                if (std::fabs(c.v) > 4.0f) {
                    toast = "Pare o carro para sair";
                    toastT = 1.8f;
                } else {
                    int side = 0;  // 0 = esquerda (preferida), 1 = direita se a esquerda estiver bloqueada
                    float ox, oz;
                    CarSystem::LocalXZ(c, -(c.model->hw + 0.9f), c.model->seat.z, ox, oz);
                    if (!map.IsFree(ox, oz, 0.5f)) {
                        float rx, rz;
                        CarSystem::LocalXZ(c, (c.model->hw + 0.9f), c.model->seat.z, rx, rz);
                        if (map.IsFree(rx, rz, 0.5f)) { side = 1; ox = rx; oz = rz; }
                    }
                    player.LeaveSeat(map, ox, oz, c.yaw);
                    camYaw = camYawS;
                    camPitch = -0.12f;  // como o JS ao sair do carro
                    c.occupied = false;
                    c.doorGoal[side] = CarSystem::kDoorOpen;
                    doorCar = myCar; doorSide = side; doorTimer = 0.8f;
                    myCar = -1;
                }
            }
        }
        if (doorTimer > 0) {
            doorTimer -= dt;
            if (doorTimer <= 0 && doorCar >= 0) cars.At(doorCar).doorGoal[doorSide] = 0;
        }
        if (toastT > 0) toastT -= dt;

        // ---------- física de todos os carros ----------
        for (int i = 0; i < cars.Count(); i++) {
            Car& c = cars.At(i);
            if (i == myCar && !freeCam) cars.Step(c, dt, in.moveY, in.moveX, in.jumpHeld || in.fireHeld, map);  // fogo = freio de mão no carro (JS)
            else cars.Step(c, dt, 0, 0, true, map);  // estacionado: freio de mão
        }

        // ---------- player + câmera + armas ----------
        haveHeld = false;
        armedHud = false;
        hideSelf = false;
        if (freeCam) {
            tpInit = false;
            float sp = (IsKeyDown(KEY_LEFT_SHIFT) ? 60.0f : 15.0f) * dt;
            Vector3 mv = {((IsKeyDown(KEY_W) ? 1.f : 0.f) - (IsKeyDown(KEY_S) ? 1.f : 0.f)) * sp,
                          ((IsKeyDown(KEY_D) ? 1.f : 0.f) - (IsKeyDown(KEY_A) ? 1.f : 0.f)) * sp,
                          ((IsKeyDown(KEY_SPACE) ? 1.f : 0.f) - (IsKeyDown(KEY_LEFT_CONTROL) ? 1.f : 0.f)) * sp};
            UpdateCameraPro(&cam, mv, Vector3{in.lookDX * 40.0f, in.lookDY * 40.0f, 0.0f}, 0.0f);
            weapons.Update(dt, map, &cars, enemyHit);
        } else if (myCar >= 0) {
            Car& c = cars.At(myCar);
            const CarModel& M = *c.model;
            tpInit = false;
            V3 seat = M4Point(cars.BaseMatrix(c), V3{M.seat.x, M.seat.y - 0.49f, M.seat.z - 0.04f});
            player.UpdateSeated(dt, seat, c.yaw);

            // câmera de perseguição (chasePose do JS): segue o giro do carro; o mouse/dedo orbita
            orbY -= in.lookDX;
            orbP = std::fmax(-0.3f, std::fmin(1.0f, orbP + in.lookDY * 0.8f));
            if (in.lookDX == 0 && in.lookDY == 0) {
                float k = std::exp(-dt * 1.2f);
                orbY *= k;
                orbP *= k;
            }
            camYawS += AngDiff(camYawS, c.yaw + orbY) * std::fmin(1.0f, dt * 3.5f);
            const float D = 6.3f, H = 2.5f + orbP * 3.0f;
            cam.position = {c.x + std::sin(camYawS) * D, c.y + H, c.z + std::cos(camYawS) * D};
            float minY = map.HeightAt(cam.position.x, cam.position.z) + 0.8f;
            if (cam.position.y < minY) cam.position.y = minY;
            cam.target = {c.x, c.y + 1.1f, c.z};
            cam.fovy = 65;
            adsK = 0;
            weapons.Update(dt, map, &cars, enemyHit);
        } else {
            // sensibilidade como no JS: proporcional ao FOV e 30% mais lenta mirando (ST.sensA = 0,7)
            const float sens = (tpc.fov() / TpCamera::kBaseFov) * (adsK > 0.5f ? 0.7f : 1.0f);
            camYaw -= in.lookDX * sens;
            camPitch = std::fmax(-1.1f, std::fmin(1.1f, camPitch - in.lookDY * sens));  // arrastar para baixo = olhar para baixo

            const bool armed = weapons.Count() > 0 && !player.dead;
            const bool melee = armed && weapons.Def().melee;
            const bool sniper = armed && !melee && std::strcmp(weapons.Def().key, "snip") == 0;
            adsK += ((armed && !melee && in.adsHeld ? 1.f : 0.f) - adsK) * std::fmin(1.0f, dt * 10.0f);
            // aimM do JS: mirando, atirando ou atirou há menos de 1,5 s -> o corpo gira para onde a câmera olha e a arma sobe
            const bool aimOn = armed && ((!melee && in.adsHeld) || in.fireHeld || weapons.SinceShot() < 1.5f);
            const float vyBefore = player.vy();
            const bool airBefore = !player.onGround();
            player.Update(dt, in, camYaw, map, aimOn);

            // ---- câmera 3ª pessoa por cima do ombro (tpPose do HTML): olho + recuo/ombro/altura, FOV, colisão com chão/prédios ----
            if (!tpInit) { tpc.Reset(map, player.pos, cam.fovy); tpInit = true; }
            TpCamera::In ci;
            ci.pos = player.pos; ci.yaw = camYaw; ci.pitch = camPitch; ci.ads = adsK;
            ci.crouch = player.crouched(); ci.sprint = player.sprinting(); ci.sniper = sniper;
            ci.landed = airBefore && player.onGround() && vyBefore - PlayerCfg::kGravity * std::fmin(dt, 0.1f) < -5.0f;
            tpc.Update(dt, ci, map);
            cam.position = {tpc.pos().x, tpc.pos().y, tpc.pos().z};
            cam.target = {tpc.pos().x + tpc.fwd().x, tpc.pos().y + tpc.fwd().y, tpc.pos().z + tpc.fwd().z};  // mesma rotação do olho
            cam.fovy = tpc.fov();
            hideSelf = !tpc.bodyVisible();
            armedHud = armed;

            if (armed) {
                // ponto que o centro da tela cobre (MPX.aim do JS): raio a partir da câmera, 0,4 m depois do olho
                V3 aim = WeaponSystem::AimPoint(V3{cam.position.x, cam.position.y, cam.position.z}, tpc.fwd(), tpc.aimStart(), map, &cars);
                // tronco + braços por IK segurando a arma (e a animação de recarregar, como no HTML)
                Player::HoldPose hp2;
                hp2.dt = dt; hp2.camYaw = camYaw; hp2.look = camPitch; hp2.aimOn = aimOn; hp2.melee = melee;
                if (weapons.ReloadLeft() > 0 && !melee) {  // coreografia da recarga (pente fora, cinto, encaixe, armar...)
                    hp2.reload = weapons.ReloadProgress();
                    hp2.rspec = &weapons.CurSpec();
                    hp2.rEmpty = weapons.ReloadEmpty();
                    hp2.rShells = weapons.ReloadShells();
                }
                if (melee && weapons.SinceShot() < 0.28f) hp2.swing = weapons.SinceShot() / 0.28f;  // swT do JS: 0,28 s
                player.ApplyHold(hp2);
                float bumpP = 0, bumpR = 0;
                player.ReloadPose(bumpP, bumpR);
                heldM = weapons.HeldMatrix(player.HandWorld(), player.holdYaw(), player.holdPitch() + bumpP, bumpR);
                weapons.SetAnchors(heldM, player.LeftHandWorld());  // de onde saem o pente jogado fora e as cápsulas
                haveHeld = !hideSelf;
                // o tiro sai do cano e converge no ponto mirado; com o corpo escondido (câmera na parede / luneta) sai do olho
                V3 muz = haveHeld ? weapons.MuzzleWorld(heldM) : tpc.eye();
                if (in.fireHeld) {
                    FireResult fr = weapons.Fire(muz, aim, adsK, player.crouched());
                    if (fr.fired) {
                        audio.Play(fr.melee ? GameAudio::kSwish : GameAudio::kShot, fr.melee ? 0.5f : 0.6f, 0.92f + 0.16f * (float)GetRandomValue(0, 100) / 100.0f);
                        if (!fr.melee) enemies.Hear(player.pos.x, player.pos.z, std::atan2(-(aim.x - muz.x), -(aim.z - muz.z)));
                    }
                    if (fr.fired && !fr.melee) {
                        camPitch = std::fmax(-1.1f, std::fmin(1.1f, camPitch + fr.kickPitch));  // recuo: a mira sobe
                        camYaw += fr.kickYaw;
                    }
                }
            } else {
                player.ApplyReactOnly();  // sem arma (ou morrendo): a reação a tiro ainda aparece no corpo
            }
            weapons.Update(dt, map, &cars, enemyHit);
        }

        if (mp.role() != MpSystem::kOff) {
            LocalState ls;
            ls.x = player.pos.x; ls.y = player.pos.y; ls.z = player.pos.z; ls.yaw = myCar >= 0 ? cars.At(myCar).yaw : player.yaw;
            ls.speed = myCar >= 0 ? 0.0f : plSpeed; ls.hp = hp; ls.crouch = player.crouched(); ls.dead = player.dead || hp <= 0;
            mp.Update(dt, zombies, ls);
            if (mp.role() == MpSystem::kOff) {  // caiu a conexão (cliente): volta ao menu
                zombies.SetClientMode(false);
                inMenu = true;
                if (!touchMode) EnableCursor();
                continue;
            }
        }
        zombies.Update(dt, &cars);
        {
            PlayerView pv;
            pv.x = player.pos.x; pv.y = player.pos.y; pv.z = player.pos.z;
            pv.crouch = player.crouched(); pv.eyeY = player.pos.y + (pv.crouch ? 1.0f : 1.6f);
            pv.speed = plSpeed; pv.dead = player.dead || hp <= 0;
            enemies.SetPlayer(pv);
            enemies.Update(dt, &cars);
            world.Update(dt, player.pos.x, player.pos.z, player.dead || hp <= 0);
            if (weapons.hitMarkT > lastHM + 0.01f) audio.Play(GameAudio::kHit, 0.4f);
            lastHM = weapons.hitMarkT;
            saveT += dt;
            if (saveT > 20.0f && hp > 0 && !player.dead && !shop.open && mp.role() == MpSystem::kOff) { saveT = 0; SaveGame(savePath, buildSave()); }
        }

        BeginDrawing();
        ClearBackground(Color{135, 206, 235, 255});
        Camera3D dcam = cam;  // câmera de desenho: com tremor (golpe do tank, explosão)
        if (zombies.shake > 0.02f) {
            auto rnd = [] { return (float)GetRandomValue(-500, 500) / 1000.0f; };
            dcam.position.x += rnd() * zombies.shake * 0.5f;
            dcam.position.y += rnd() * zombies.shake * 0.5f;
            dcam.position.z += rnd() * zombies.shake * 0.5f;
        }
        BeginMode3D(dcam);
        map.Draw();
        cars.Draw();
        if (!hideSelf) player.Draw();
        zombies.Draw(dcam, (float)GetTime());
        enemies.Draw((float)GetTime());
        mp.Draw();
        world.Draw((float)GetTime());
        if (haveHeld) {
            weapons.DrawHeld(heldM, player.gunMagHidden());  // sem o pente do modelo enquanto ele está fora
            if (player.magVisible()) weapons.DrawReloadProp(player.reloadProp(), player.magWorld(), heldM);  // pente/cartucho na mão esquerda
        }
        if (showBoxes) {
            for (const auto& b : map.boxes)
                DrawCubeWiresV(Vector3{b[0], (b[4] + b[5]) * 0.5f, b[1]}, Vector3{b[2] * 2, b[5] - b[4], b[3] * 2},
                               Color{255, 0, 0, 160});
        }
        if (showMarkers) {
            DrawCube(Vector3{map.house.x, map.house.y + 10, map.house.z}, 1, 20, 1, RED);
            DrawCube(Vector3{map.shop.x, map.HeightAt(map.shop.x, map.shop.z) + 10, map.shop.z}, 1, 20, 1, YELLOW);
            for (const auto& p : map.policeCars) DrawCube(Vector3{p.x, map.HeightAt(p.x, p.z) + 5, p.z}, 1, 10, 1, BLUE);
            for (const auto& p : map.stations) DrawCube(Vector3{p.x, map.HeightAt(p.x, p.z) + 8, p.z}, 1, 16, 1, GREEN);
        }
        weapons.DrawWorld();
        EndMode3D();
        zombies.DrawLabels(dcam);
        mp.DrawLabels(dcam);

        // vômito do boomer: cobre a tela de verde
        if (zombies.bile() > 0 && !player.dead) {
            float a = std::fmin(0.9f, zombies.bile() / 1.5f);
            DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{120, 150, 25, (unsigned char)(a * 190)});
            DrawCircle((int)(GetScreenWidth() * 0.12f), (int)(GetScreenHeight() * 0.22f), GetScreenHeight() * 0.17f, Color{190, 205, 70, (unsigned char)(a * 200)});
            DrawCircle((int)(GetScreenWidth() * 0.82f), (int)(GetScreenHeight() * 0.30f), GetScreenHeight() * 0.20f, Color{190, 205, 70, (unsigned char)(a * 200)});
            DrawCircle((int)(GetScreenWidth() * 0.40f), (int)(GetScreenHeight() * 0.78f), GetScreenHeight() * 0.23f, Color{190, 205, 70, (unsigned char)(a * 200)});
        }
        // dano: borda vermelha (e vida baixa deixa a tela avermelhada)
        if (dmgFlash > 0 || (hp < 30 && !player.dead))
            DrawRectangleLines(0, 0, GetScreenWidth(), GetScreenHeight(), Color{255, 40, 40, (unsigned char)(std::fmin(1.0f, dmgFlash + (hp < 30 ? 0.35f : 0.0f)) * 255)});

        // ---------- HUD ----------
        input.DrawHud();
        DrawFPS(10, 10);
        const int W = GetScreenWidth(), H = GetScreenHeight();
        {
            // vida + mortes + pontos + onda
            DrawRectangle(W / 2 - 150, 12, 300, 14, Color{0, 0, 0, 120});
            Color hc = hp > 50 ? Color{76, 217, 100, 255} : (hp > 25 ? Color{255, 204, 0, 255} : Color{255, 59, 48, 255});
            DrawRectangle(W / 2 - 150, 12, (int)(3.0f * std::fmax(0.0f, hp)), 14, hc);
            char hb[160];
            if (ar > 0) DrawRectangle(W / 2 - 150, 28, (int)(3.0f * ar), 5, Color{80, 150, 255, 230});
            if (hm > 0) DrawRectangle(W / 2 - 150, 34, (int)(3.0f * hm), 4, Color{200, 200, 90, 230});
            if (mode == 0) std::snprintf(hb, sizeof(hb), "VIDA %d   MORTES %d   PONTOS %d", (int)std::ceil(std::fmax(0.0f, hp)), zombies.kills, zombies.pts);
            else std::snprintf(hb, sizeof(hb), "VIDA %d   MORTES %d   $%d", (int)std::ceil(std::fmax(0.0f, hp)), enemies.kills, enemies.cash);
            DrawText(hb, W / 2 - MeasureText(hb, 20) / 2, 40, 20, WHITE);
            if (mode == 0) {
                if (zombies.wave > 0) std::snprintf(hb, sizeof(hb), "ONDA %d   ZUMBIS RESTANTES %d", zombies.wave, zombies.left);
                else std::snprintf(hb, sizeof(hb), "A primeira onda chega em %d s", zombies.cd);
                if (zombies.wave > 0 && zombies.left == 0) std::snprintf(hb, sizeof(hb), "ONDA %d LIMPA - proxima em %d s", zombies.wave, zombies.cd);
            } else {
                int na = 0;
                for (const auto& e : enemies.enemies()) if (!e.dead) na++;
                std::snprintf(hb, sizeof(hb), "INIMIGOS %d   VIATURAS NA RUA %d   (a cada 3 mortes sai uma viatura)", na, (int)enemies.pcars().size());
            }
            DrawText(hb, W / 2 - MeasureText(hb, 20) / 2, 64, 20, Color{255, 220, 120, 255});
            {   // itens
                char ib[96];
                std::snprintf(ib, sizeof(ib), "KITS %d (H)   SINALIZADOR %d (G)   LOJA (B)", kits, flares);
                DrawText(ib, W - MeasureText(ib, 18) - 12, H - 28, 18, Color{255, 255, 255, 220});
                if (healT > 0) {
                    DrawRectangle(W / 2 - 80, H / 2 + 100, 160, 10, Color{0, 0, 0, 140});
                    DrawRectangle(W / 2 - 80, H / 2 + 100, (int)(160 * (1.0f - healT / 1.6f)), 10, Color{90, 230, 120, 255});
                    DrawText("CURANDO...", W / 2 - 50, H / 2 + 80, 18, WHITE);
                }
            }
            int fy = 94;
            for (const auto& f : zombies.feed) {
                DrawText(f.s.c_str(), W / 2 - MeasureText(f.s.c_str(), 18) / 2, fy, 18, Color{255, 255, 255, (unsigned char)(std::fmin(1.0f, f.t) * 255)});
                fy += 22;
            }
            if (pushT > 0) DrawText("EMPURRAO!", W / 2 - 60, H / 2 + 40, 24, Color{255, 255, 255, 220});
            if (player.dead && hp <= 0 && !player.dying()) {
                DrawRectangle(0, 0, W, H, Color{120, 0, 0, 110});
                const char* t1 = "VOCE MORREU";
                DrawText(t1, W / 2 - MeasureText(t1, 48) / 2, H / 2 - 50, 48, WHITE);
                const char* t2 = touchMode ? "Toque em PULAR ou FOGO para recomecar" : "R, Espaco ou clique para recomecar";
                DrawText(t2, W / 2 - MeasureText(t2, 22) / 2, H / 2 + 10, 22, WHITE);
                char sb[96];
                if (mode == 0) std::snprintf(sb, sizeof(sb), "Onda %d   Mortes %d   Pontos %d", zombies.wave, zombies.kills, zombies.pts);
                else std::snprintf(sb, sizeof(sb), "Mortes %d   Dinheiro $%d", enemies.kills, enemies.cash);
                DrawText(sb, W / 2 - MeasureText(sb, 20) / 2, H / 2 + 44, 20, Color{255, 220, 120, 255});
            }
        }
        if (myCar >= 0) {
            char buf[48];
            std::snprintf(buf, sizeof(buf), "%d km/h", (int)std::fabs(cars.At(myCar).v * 3.6f));
            DrawText(buf, W / 2 - 40, H - 50, 28, WHITE);
        } else if (armedHud) {
            if (tpc.scoped()) {
                // luneta do sniper (#scope do HTML): tudo preto fora de um círculo de 30,5% do menor lado, com a cruz fina
                const float R = std::fmin((float)W, (float)H) * 0.305f, cxs = W * 0.5f, cys = H * 0.5f;
                DrawRing(Vector2{cxs, cys}, R, std::sqrt((float)W * W + (float)H * H) * 0.5f + 4.0f, 0.0f, 360.0f, 96, BLACK);
                DrawRectangle((int)(cxs - R), (int)cys, (int)(2 * R), 1, BLACK);
                DrawRectangle((int)cxs, (int)(cys - R), 1, (int)(2 * R), BLACK);
            } else {
                DrawCrosshair(weapons.hitMarkT > 0, weapons.Def().spread * (1.f - adsK * 0.65f));
            }
            const WeaponDef& wd = weapons.Def();
            const WeaponState& ws = weapons.State();
            char buf[96];
            if (weapons.ReloadLeft() > 0) std::snprintf(buf, sizeof(buf), "%s  recarregando...", wd.name);
            else if (wd.melee) std::snprintf(buf, sizeof(buf), "%s  corpo a corpo", wd.name);
            else std::snprintf(buf, sizeof(buf), "%s  %d / %d", wd.name, ws.cur, ws.res);
            DrawText(buf, 20, H - 70, 26, WHITE);
            // lista de armas (slots)
            for (int i = 0; i < weapons.Count(); i++) {
                const WeaponDef& d = weapons.DefAt(i);
                DrawText(d.shortName, 20 + i * 62, H - 100, 16, i == weapons.CurrentSlot() ? YELLOW : Color{255, 255, 255, 150});
            }
            // fôlego
            DrawRectangle(20, H - 36, 160, 8, Color{0, 0, 0, 110});
            DrawRectangle(20, H - 36, (int)(1.6f * player.stamina()), 8, Color{120, 220, 120, 230});
        }
        if (myCar < 0 && !player.dead && cars.Nearest(player.pos.x, player.pos.z, 3.0f) >= 0) {
            DrawText(touchMode ? "ENTRAR para dirigir" : "E para entrar no carro", W / 2 - 100, H - 90, 22, WHITE);
        }
        if (!player.dead && myCar < 0 && world.CrateReady(player.pos.x, player.pos.z))
            DrawText(touchMode ? "ENTRAR para abrir a caixa" : "E para abrir a caixa do airdrop", W / 2 - 150, H - 120, 22, Color{255, 200, 80, 255});
        else if (!player.dead && myCar < 0 && (nearGunShop() || nearStation()))
            DrawText(nearGunShop() ? "B / LOJA: armaria" : "B / LOJA: suprimentos da delegacia", W / 2 - 150, H - 120, 22, Color{255, 220, 120, 255});
        {   // minimapa
            int ms = std::max(120, std::min(W, H) * 28 / 100);
            std::vector<MapMarker> mk;
            for (const auto& z : zombies.zombies()) if (!z.d && zombies.enabled) mk.push_back({z.x, z.z, z.t == 'w' ? Color{230, 60, 50, 255} : Color{255, 160, 40, 255}, 2.5f});
            for (const auto& e : enemies.enemies()) if (!e.dead) mk.push_back({e.x, e.z, e.chase ? Color{255, 60, 60, 255} : Color{220, 120, 120, 255}, 3.f});
            for (int i = 0; i < cars.Count(); i++) if (cars.At(i).model && cars.At(i).model->police) mk.push_back({cars.At(i).x, cars.At(i).z, Color{70, 130, 255, 255}, 3.5f});
            for (const auto& s : map.stations) mk.push_back({s.x, s.z, Color{80, 230, 120, 255}, 4.f});
            mk.push_back({map.shop.x, map.shop.z, Color{255, 220, 60, 255}, 4.f});
            for (const auto& r : mp.remotes()) mk.push_back({r.x, r.z, Color{90, 190, 255, 255}, 4.f});
            for (const auto& p : world.picks()) if (!p.taken && p.kind == WorldItems::kFlare) mk.push_back({p.x, p.z, Color{255, 120, 40, 255}, 3.f});
            if (const WorldItems::Crate* c = world.crate()) mk.push_back({c->x, c->z, Color{255, 140, 0, 255}, 5.f});
            minimap.Draw(10, 56, ms, player.pos.x, player.pos.z, myCar >= 0 ? cars.At(myCar).yaw : player.yaw, mk);
        }
        if (mp.role() != MpSystem::kOff) {   // status do co-op (abaixo do minimapa)
            int ms2 = std::max(120, std::min(W, H) * 28 / 100);
            int ty = 56 + ms2 + 10;
            DrawText(mp.status().c_str(), 10, ty, 16, Color{120, 200, 255, 255});
            for (const auto& r : mp.remotes()) {
                ty += 18;
                char pb[96];
                std::snprintf(pb, sizeof(pb), "%s  vida %d%s", r.name.c_str(), (int)std::ceil(std::fmax(0.0f, r.hp)), r.dead ? " (caido)" : "");
                DrawText(pb, 10, ty, 16, WHITE);
            }
        }
        if (toastT > 0) DrawText(toast.c_str(), W / 2 - MeasureText(toast.c_str(), 24) / 2, H / 2 - 120, 24, YELLOW);
        if (weapons.messageT > 0) DrawText(weapons.message.c_str(), W / 2 - 100, H / 2 + 80, 24, Color{255, 120, 120, 255});
        if (!touchMode) {
            DrawText("WASD | Shift correr | mouse atira/mira | R recarrega | Q empurra | H kit | G sinalizador | B loja | 1-9 armas | Espaco pula | C agacha | E carro | F5 armas | F1 F2 F3",
                     10, 34, 16, BLACK);
        }
        shop.Draw();
        EndDrawing();
    }

    const bool wasMp = mp.role() != MpSystem::kOff;
    mp.Unload();
    if (!inMenu && hp > 0 && !player.dead && !wasMp) SaveGame(savePath, buildSave());
    minimap.Unload();
    audio.Unload();
    enemies.Unload();
    zombies.Unload();
    weapons.Unload();
    player.Unload();
    cars.Unload();
    map.Unload();
    CloseWindow();
    return 0;
}
