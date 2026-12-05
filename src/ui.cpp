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
    const char* labels[5] = {"ZUMBIS  (1)", "SOLDADOS E POLICIA  (2)", "CONTINUAR  (3)", "CO-OP: HOSPEDAR  (4)", "CO-OP: ENTRAR  (5)"};
    const char* subs[5] = {"ondas de zumbis, boomer, tank, hunter...", "18 soldados + viaturas da policia a cada 3 mortes", "carrega o ultimo jogo salvo",
                           "voce vira o host (porta 7777, ate 4 jogadores)", "digite o IP do host abaixo"};
    int bw = std::min(W - 40, 520), bh = std::max(52, H / 12), gap = 8, x = W / 2 - bw / 2, y0 = H / 6;
    int choice = 0;
    Vector2 m = GetMousePosition();
    for (int i = 0; i < 5; i++) {
        bool dis = (i == 2 && !hasSave);
        int y = y0 + i * (bh + gap);
        bool hover = m.x >= x && m.x <= x + bw && m.y >= y && m.y <= y + bh;
        DrawRectangle(x, y, bw, bh, dis ? Color{40, 40, 46, 255} : (hover ? Color{80, 100, 160, 255} : Color{50, 56, 74, 255}));
        DrawText(labels[i], x + 14, y + 6, 22, dis ? Color{120, 120, 120, 255} : WHITE);
        DrawText(subs[i], x + 14, y + bh - 22, 14, Color{180, 180, 190, 255});
        if (!dis && hover && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) choice = i + 1;
    }
    // campo de IP (teclado; no celular use --join IP ou o IP salvo)
    int fy = y0 + 5 * (bh + gap) + 6;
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
