#include "ui.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>

void Minimap::Build(const MapSF& map) {
    w_ = (int)((MapSF::X1 - MapSF::X0) / kMpp);
    h_ = (int)((MapSF::Z1 - MapSF::Z0) / kMpp);
    Color* px = (Color*)MemAlloc(w_ * h_ * sizeof(Color));
    for (int j = 0; j < h_; j++)
        for (int i = 0; i < w_; i++) {
            float x = MapSF::X0 + (i + .5f) * kMpp, z = MapSF::Z0 + (j + .5f) * kMpp;
            uint8_t f = map.FlagsAt(x, z);
            Color c;
            if (!(f & 8)) c = Color{34, 58, 92, 255};           // fora da cidade (água)
            else if (f & 2) c = Color{88, 88, 92, 255};         // rua
            else if (f & 4) c = Color{140, 140, 134, 255};      // calçada
            else c = Color{62, 98, 58, 255};                    // quarteirão
            px[j * w_ + i] = c;
        }
    for (const auto& b : map.boxes) {  // prédios/obstáculos
        if (b[4] < -50 || b[2] < .4f || b[3] < .4f) continue;
        int x0 = std::max(0, (int)((b[0] - b[2] - MapSF::X0) / kMpp)), x1 = std::min(w_ - 1, (int)((b[0] + b[2] - MapSF::X0) / kMpp));
        int z0 = std::max(0, (int)((b[1] - b[3] - MapSF::Z0) / kMpp)), z1 = std::min(h_ - 1, (int)((b[1] + b[3] - MapSF::Z0) / kMpp));
        for (int j = z0; j <= z1; j++) for (int i = x0; i <= x1; i++) px[j * w_ + i] = Color{46, 46, 52, 255};
    }
    Image img{px, w_, h_, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    tex_ = LoadTextureFromImage(img);
    UnloadImage(img);
}

void Minimap::Unload() { if (tex_.id > 0) UnloadTexture(tex_); tex_ = Texture2D{}; }

void Minimap::Draw(int x, int y, int size, float cx, float cz, float yaw, const std::vector<MapMarker>& markers) const {
    if (tex_.id == 0) return;
    float half = kWindow / 2;
    float wx0 = std::max(MapSF::X0, std::min(MapSF::X1 - kWindow, cx - half));
    float wz0 = std::max(MapSF::Z0, std::min(MapSF::Z1 - kWindow, cz - half));
    Rectangle src{(wx0 - MapSF::X0) / kMpp, (wz0 - MapSF::Z0) / kMpp, kWindow / kMpp, kWindow / kMpp};
    DrawRectangle(x - 3, y - 3, size + 6, size + 6, Color{0, 0, 0, 180});
    DrawTexturePro(tex_, src, Rectangle{(float)x, (float)y, (float)size, (float)size}, Vector2{0, 0}, 0, WHITE);
    auto toS = [&](float wx, float wz, float& sx, float& sy) { sx = x + (wx - wx0) / kWindow * size; sy = y + (wz - wz0) / kWindow * size; return sx >= x && sx <= x + size && sy >= y && sy <= y + size; };
    for (const auto& m : markers) {
        float sx, sy;
        if (toS(m.x, m.z, sx, sy)) DrawCircle((int)sx, (int)sy, m.r, m.c);
    }
    float px, py;
    toS(cx, cz, px, py);
    // seta do jogador (yaw 0 olha para -Z = para cima no mapa)
    float fx = -std::sin(yaw), fz = -std::cos(yaw), s = size * .035f;
    Vector2 a{px + fx * s * 1.8f, py + fz * s * 1.8f}, b{px - fx * s + fz * s, py - fz * s - fx * s}, c{px - fx * s - fz * s, py - fz * s + fx * s};
    DrawTriangle(a, c, b, WHITE);
    DrawRectangleLines(x, y, size, size, Color{255, 255, 255, 200});
}

// ---------------------------------------------------------------- loja ----------------------------------------------------------------
void ShopUI::Open(const std::string& t, std::function<std::vector<ShopItem>()> b, std::function<int()> w, const std::string& cur) {
    open = true; title = t; build = std::move(b); wallet = std::move(w); currency = cur; sel_ = 0; scroll_ = 0;
}

bool ShopUI::Update(float dt) {
    (void)dt;
    if (!open) return false;
    cache_ = build();
    const int H = GetScreenHeight(), W = GetScreenWidth();
    const int rowH = std::max(54, H / 11), top = std::max(70, H / 8), listH = H - top - rowH;
    const int n = (int)cache_.size();
    const int px = W / 2 - std::min(W - 20, 640) / 2, pw = std::min(W - 20, 640);
    bool bought = false;
    auto buy = [&](int i) {
        if (i < 0 || i >= n) return;
        const ShopItem& it = cache_[i];
        int w = wallet();
        if (!it.enabled || w < it.price) { if (onBuy) onBuy(false); return; }
        if (it.act) it.act();
        if (onBuy) onBuy(true);
        bought = true;
    };
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_B)) { open = false; return false; }
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) sel_ = std::min(n - 1, sel_ + 1);
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) sel_ = std::max(0, sel_ - 1);
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) buy(sel_);
    for (int k = 0; k < 9 && k < n; k++) if (IsKeyPressed(KEY_ONE + k)) buy(k);
    scroll_ -= GetMouseWheelMove() * rowH;
    // arrastar para rolar (toque) / clicar numa linha
    Vector2 m = GetMousePosition();
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) { dragging_ = true; dragY_ = m.y; }
    if (dragging_ && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) { scroll_ -= (m.y - dragY_); dragY_ = m.y; }
    if (dragging_ && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        dragging_ = false;
        Vector2 d = GetMouseDelta();
        if (std::fabs(d.y) < 4 && m.x >= px && m.x <= px + pw && m.y >= top && m.y <= top + listH) {
            int i = (int)((m.y - top + scroll_) / rowH);
            if (i >= 0 && i < n) { sel_ = i; buy(i); }
        }
        if (m.y > H - rowH && m.x > W / 2 - 120 && m.x < W / 2 + 120) open = false;  // botão FECHAR
    }
    float maxS = std::max(0.f, n * (float)rowH - listH);
    scroll_ = std::max(0.f, std::min(maxS, scroll_));
    return bought;
}

void ShopUI::Draw() const {
    if (!open) return;
    const int H = GetScreenHeight(), W = GetScreenWidth();
    const int rowH = std::max(54, H / 11), top = std::max(70, H / 8), listH = H - top - rowH;
    const int pw = std::min(W - 20, 640), px = W / 2 - pw / 2;
    DrawRectangle(0, 0, W, H, Color{0, 0, 0, 190});
    DrawText(title.c_str(), W / 2 - MeasureText(title.c_str(), 30) / 2, 14, 30, WHITE);
    char wb[64];
    std::snprintf(wb, sizeof(wb), "%d %s", wallet(), currency.c_str());
    DrawText(wb, W / 2 - MeasureText(wb, 24) / 2, 46, 24, Color{255, 220, 120, 255});
    BeginScissorMode(px, top, pw, listH);
    int n = (int)cache_.size();
    for (int i = 0; i < n; i++) {
        int y = top + i * rowH - (int)scroll_;
        if (y + rowH < top || y > top + listH) continue;
        const ShopItem& it = cache_[i];
        bool afford = it.enabled && wallet() >= it.price;
        DrawRectangle(px, y + 2, pw, rowH - 4, i == sel_ ? Color{70, 90, 140, 230} : Color{35, 38, 48, 230});
        DrawText(it.name.c_str(), px + 12, y + 8, 22, afford ? WHITE : Color{150, 150, 150, 255});
        DrawText(it.desc.c_str(), px + 12, y + rowH - 26, 16, Color{190, 190, 200, 255});
        char pb[32];
        std::snprintf(pb, sizeof(pb), it.enabled ? "%d" : "---", it.price);
        DrawText(pb, px + pw - 12 - MeasureText(pb, 22), y + 8, 22, afford ? Color{255, 220, 120, 255} : Color{200, 90, 90, 255});
    }
    EndScissorMode();
    DrawRectangle(W / 2 - 120, H - rowH + 6, 240, rowH - 12, Color{120, 40, 40, 240});
    DrawText("FECHAR (B / Esc)", W / 2 - MeasureText("FECHAR (B / Esc)", 20) / 2, H - rowH + rowH / 2 - 12, 20, WHITE);
}

// ---------------------------------------------------------------- menu ----------------------------------------------------------------
int MenuUpdateDraw(bool hasSave, std::string& addr) {
    const int W = GetScreenWidth(), H = GetScreenHeight();
    ClearBackground(Color{14, 16, 22, 255});
    const char* t = "DRILL Z";
    DrawText(t, W / 2 - MeasureText(t, 56) / 2, H / 24, 56, Color{230, 60, 50, 255});
    const char* labels[6] = {"ZUMBIS  (1)", "SOLDADOS E POLICIA  (2)", "CONTINUAR  (3)", "CO-OP: HOSPEDAR  (4)", "CO-OP: ENTRAR  (5)", "ROUPAS"};
    const char* subs[6] = {"ondas de zumbis, boomer, tank, hunter...", "18 soldados + viaturas da policia a cada 3 mortes", "carrega o ultimo jogo salvo",
                           "voce vira o host (porta 7777, ate 4 jogadores)", "digite o IP do host abaixo", "escolha camisa, calca, cabelo, chapeu e tom de pele"};
    int bw = std::min(W - 40, 520), bh = std::max(52, H / 12), gap = 8, x = W / 2 - bw / 2, y0 = H / 6;
    int choice = 0;
    Vector2 m = GetMousePosition();
    for (int i = 0; i < 6; i++) {
        bool dis = (i == 2 && !hasSave);
        int y = y0 + i * (bh + gap);
        bool hover = m.x >= x && m.x <= x + bw && m.y >= y && m.y <= y + bh;
        DrawRectangle(x, y, bw, bh, dis ? Color{40, 40, 46, 255} : (hover ? Color{80, 100, 160, 255} : Color{50, 56, 74, 255}));
        DrawText(labels[i], x + 14, y + 6, 22, dis ? Color{120, 120, 120, 255} : WHITE);
        DrawText(subs[i], x + 14, y + bh - 22, 14, Color{180, 180, 190, 255});
        if (!dis && hover && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) choice = i + 1;
    }
    // campo de IP (teclado; no celular use --join IP ou o IP salvo)
    int fy = y0 + 6 * (bh + gap) + 6;
    DrawText("IP do host:", x, fy, 18, Color{200, 200, 210, 255});
    DrawRectangle(x + 120, fy - 4, bw - 120, 30, Color{30, 32, 40, 255});
    DrawRectangleLines(x + 120, fy - 4, bw - 120, 30, Color{120, 130, 170, 255});
    DrawText((addr + "_").c_str(), x + 128, fy, 20, WHITE);
    for (int ch = GetCharPressed(); ch > 0; ch = GetCharPressed())
        if (((ch >= '0' && ch <= '9') || ch == '.' || ch == ':' || (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '-') && addr.size() < 40) addr += (char)ch;
    if (IsKeyPressed(KEY_BACKSPACE) && !addr.empty()) addr.pop_back();
    if (IsKeyPressed(KEY_F1)) choice = 1;
    if (IsKeyPressed(KEY_F2)) choice = 2;
    if (IsKeyPressed(KEY_F3) && hasSave) choice = 3;
    if (IsKeyPressed(KEY_F4)) choice = 4;
    if (IsKeyPressed(KEY_F5)) choice = 5;
    DrawText("Atalhos: F1..F5 (as teclas 1..5 digitam no campo de IP)", x, fy + 38, 14, Color{150, 150, 160, 255});
    return choice;
}

// ---------------------------------------------------------------------------------------------
// Tela de roupas
// ---------------------------------------------------------------------------------------------
namespace {
struct ORow { enum K { Slot, Tone, HairC, Preset, Actions } k; int slot = 0; };

int CurIdx(const OutfitDB& db, const OutfitState& st, int slot) {  // índice em bySlot[slot], -1 = nenhum
    if (st.st[slot].empty()) return -1;
    for (int i = 0; i < (int)db.bySlot[slot].size(); i++)
        if (db.items[db.bySlot[slot][i]].id == st.st[slot]) return i;
    return -1;
}
void StepItem(const OutfitDB& db, OutfitState& st, int slot, int dir) {
    int n = (int)db.bySlot[slot].size();
    if (n == 0) return;
    int i = CurIdx(db, st, slot) + dir;  // -1 (nenhum) .. n-1
    if (i < -1) i = n - 1;
    if (i >= n) i = -1;
    st.st[slot] = i < 0 ? std::string() : db.items[db.bySlot[slot][i]].id;
}
Color HexColor(const std::string& h, Color d) {
    if (h.size() != 7 || h[0] != '#') return d;
    auto v = [&](int o) { return (unsigned char)std::strtol(h.substr(o, 2).c_str(), nullptr, 16); };
    return Color{v(1), v(3), v(5), 255};
}
}  // namespace

bool OutfitScreenUpdateDraw(const OutfitDB& db, OutfitState& st, float& scroll, bool& changed, float& spin) {
    static int presetIdx = -1;
    static Vector2 pressPos{0, 0};
    static float dragTotal = 0;
    static bool pressedInPanel = false, pressedInPreview = false;
    changed = false;
    spin = 0;
    const int W = GetScreenWidth(), H = GetScreenHeight();
    const int panelW = std::min(W * 62 / 100, 640);
    const int rh = std::max(48, H / 13), fs = std::max(16, rh * 40 / 100);
    const int headH = rh, footH = rh + 10;
    const int viewTop = headH, viewBot = H - footH;
    const int rows = 13;  // 9 slots + pele + cor do cabelo + preset + ações
    const float contentH = (float)(rows * rh);
    const float maxScroll = std::max(0.f, contentH - (viewBot - viewTop));

    DrawRectangle(0, 0, panelW, H, Color{16, 18, 26, 235});
    DrawText("ROUPAS", 16, headH / 2 - fs / 2, fs + 6, Color{230, 60, 50, 255});
    if (!db.loaded) {
        DrawText("Catalogo de roupas nao encontrado", 16, headH + 20, fs, Color{255, 200, 80, 255});
        DrawText("(falta assets/pack/outfit.bin)", 16, headH + 20 + fs + 8, fs, Color{180, 180, 190, 255});
    }

    // ---- entrada: toque/mouse ----
    Vector2 m = GetMousePosition();
    bool tap = false;
    Vector2 tapPos{0, 0};
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        pressPos = m;
        dragTotal = 0;
        pressedInPanel = m.x < panelW;
        pressedInPreview = !pressedInPanel;
    }
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        Vector2 d = GetMouseDelta();
        dragTotal += std::fabs(d.x) + std::fabs(d.y);
        if (pressedInPanel && m.y > viewTop && m.y < viewBot) scroll -= d.y;
        if (pressedInPreview) spin += d.x;
    }
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        if (dragTotal < 14.f && pressedInPanel) { tap = true; tapPos = pressPos; }
        pressedInPanel = pressedInPreview = false;
    }
    scroll += GetMouseWheelMove() * -rh;
    scroll = std::max(0.f, std::min(scroll, maxScroll));

    auto hit = [&](Vector2 p, int x, int y, int w, int h) { return p.x >= x && p.x <= x + w && p.y >= y && p.y <= y + h; };
    const int bw = rh;  // largura dos botões de seta
    const int colW = std::min(120, panelW / 5);

    BeginScissorMode(0, viewTop, panelW, viewBot - viewTop);
    for (int r = 0; r < rows; r++) {
        int y = viewTop + r * rh - (int)scroll;
        if (y + rh < viewTop || y > viewBot) continue;
        DrawRectangle(8, y + 3, panelW - 16, rh - 6, (r % 2) ? Color{34, 38, 52, 255} : Color{40, 45, 62, 255});
        const bool isSlot = r < OutfitCfg::kSlots;
        const int midX = 8 + 110, rightBtnX = panelW - 8 - bw - (isSlot ? colW + 6 : 0);
        std::string label, value;
        int dir = 0;
        if (isSlot) {
            label = OutfitCfg::kSlotLabel[r];
            value = st.st[r].empty() ? "nenhum" : st.st[r];
        } else if (r == 9) { label = "Pele"; value = "tom " + std::to_string(st.sk + 1) + " / 5"; }
        else if (r == 10) { label = "Cabelo"; value = "cor " + std::to_string(st.hc + 1) + " / 7"; }
        else if (r == 11) { label = "Modelo"; value = (presetIdx >= 0 && presetIdx < (int)db.presets.size()) ? db.presets[presetIdx].name : "(escolher)"; }
        if (r < 12) {
            DrawText(label.c_str(), 18, y + rh / 2 - fs / 2, fs, Color{200, 205, 220, 255});
            DrawRectangle(midX, y + 6, bw, rh - 12, Color{70, 80, 120, 255});
            DrawText("<", midX + bw / 2 - MeasureText("<", fs) / 2, y + rh / 2 - fs / 2, fs, WHITE);
            DrawRectangle(rightBtnX, y + 6, bw, rh - 12, Color{70, 80, 120, 255});
            DrawText(">", rightBtnX + bw / 2 - MeasureText(">", fs) / 2, y + rh / 2 - fs / 2, fs, WHITE);
            int vx = midX + bw + 8, vw = rightBtnX - 8 - vx;
            std::string shown = value;
            while (shown.size() > 3 && MeasureText(shown.c_str(), fs) > vw) shown.pop_back();
            DrawText(shown.c_str(), vx, y + rh / 2 - fs / 2, fs, WHITE);
            if (r == 9) DrawRectangle(vx + vw - 28, y + rh / 2 - 12, 24, 24, HexColor(OutfitCfg::kTones[st.sk], WHITE));
            if (r == 10) DrawRectangle(vx + vw - 28, y + rh / 2 - 12, 24, 24, HexColor(OutfitCfg::kHair[st.hc], WHITE));
            if (isSlot) {
                int cx = panelW - 8 - colW;
                Color cc = st.tn[r].empty() ? Color{70, 80, 120, 255} : HexColor(st.tn[r], WHITE);
                DrawRectangle(cx, y + 6, colW, rh - 12, cc);
                const char* ct = "COR";
                Color tc = st.tn[r].empty() ? WHITE : Color{0, 0, 0, 255};
                DrawText(ct, cx + colW / 2 - MeasureText(ct, fs) / 2, y + rh / 2 - fs / 2, fs, tc);
            }
            if (tap) {
                if (hit(tapPos, midX, y + 6, bw, rh - 12)) dir = -1;
                else if (hit(tapPos, rightBtnX, y + 6, bw, rh - 12)) dir = 1;
                if (isSlot && hit(tapPos, panelW - 8 - colW, y + 6, colW, rh - 12) && tapPos.y > viewTop && tapPos.y < viewBot) {
                    int pi = 0;
                    for (int i = 0; i < OutfitCfg::kPaletteN; i++) if (st.tn[r] == OutfitCfg::kPalette[i]) pi = i;
                    st.tn[r] = OutfitCfg::kPalette[(pi + 1) % OutfitCfg::kPaletteN];
                    changed = true;
                }
                if (dir != 0 && tapPos.y > viewTop && tapPos.y < viewBot) {
                    if (isSlot) StepItem(db, st, r, dir);
                    else if (r == 9) st.sk = (st.sk + 5 + dir) % 5;
                    else if (r == 10) st.hc = (st.hc + 7 + dir) % 7;
                    else if (r == 11 && !db.presets.empty()) {
                        int n = (int)db.presets.size();
                        presetIdx = presetIdx < 0 ? (dir > 0 ? 0 : n - 1) : (presetIdx + n + dir) % n;
                        int sk = st.sk, hc = st.hc;
                        st = db.presets[presetIdx].o;
                        st.sk = sk; st.hc = hc;
                    }
                    changed = true;
                }
            }
        } else {  // linha de ações: ALEATORIO | SEM ROUPAS
            int half = (panelW - 24) / 2;
            DrawRectangle(12, y + 6, half, rh - 12, Color{60, 110, 70, 255});
            DrawText("ALEATORIO", 12 + half / 2 - MeasureText("ALEATORIO", fs) / 2, y + rh / 2 - fs / 2, fs, WHITE);
            DrawRectangle(16 + half, y + 6, half, rh - 12, Color{120, 60, 60, 255});
            DrawText("PADRAO", 16 + half + half / 2 - MeasureText("PADRAO", fs) / 2, y + rh / 2 - fs / 2, fs, WHITE);
            if (tap && tapPos.y > viewTop && tapPos.y < viewBot) {
                if (hit(tapPos, 12, y + 6, half, rh - 12)) { int sk = st.sk; st = db.Random(); st.sk = sk; changed = true; presetIdx = -1; }
                else if (hit(tapPos, 16 + half, y + 6, half, rh - 12)) { st = OutfitState{}; changed = true; presetIdx = -1; }
            }
        }
    }
    EndScissorMode();

    // rodapé fixo: salvar e voltar
    DrawRectangle(0, viewBot, panelW, footH, Color{16, 18, 26, 255});
    DrawRectangle(12, viewBot + 6, panelW - 24, footH - 12, Color{50, 90, 160, 255});
    const char* back = "SALVAR E VOLTAR";
    DrawText(back, panelW / 2 - MeasureText(back, fs + 2) / 2, viewBot + footH / 2 - fs / 2, fs + 2, WHITE);
    DrawText("arraste a direita para girar o personagem", panelW + 16, H - fs - 14, fs - 2, Color{200, 205, 220, 255});
    if (tap && hit(tapPos, 12, viewBot + 6, panelW - 24, footH - 12)) return true;
    if (IsKeyPressed(KEY_ESCAPE)) return true;
    return false;
}
