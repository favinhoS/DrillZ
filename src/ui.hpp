// Interface: minimapa, loja (estação e armaria) e menu inicial.
#pragma once
#include <functional>
#include <string>
#include <vector>

#include "map_sf.hpp"
#include "outfit.hpp"
#include "raylib.h"

struct MapMarker {
    float x, z;
    Color c;
    float r;
};

class Minimap {
public:
    static constexpr float kMpp = 1.5f;     // metros por pixel da textura
    static constexpr float kWindow = 160.f; // metros visíveis (lado do quadrado)
    void Build(const MapSF& map);
    void Unload();
    // quadrado (x,y,size) na tela, centrado no jogador; yaw só para a seta
    void Draw(int x, int y, int size, float cx, float cz, float yaw, const std::vector<MapMarker>& markers) const;

private:
    Texture2D tex_{};
    int w_ = 0, h_ = 0;
};

struct ShopItem {
    std::string name, desc;
    int price = 0;
    bool enabled = true;
    std::function<void()> act;
};

class ShopUI {
public:
    bool open = false;
    std::string title;
    std::function<std::vector<ShopItem>()> build;  // chamada a cada quadro enquanto aberta
    std::function<int()> wallet;
    std::string currency = "pts";
    std::function<void(bool ok)> onBuy;  // som

    void Open(const std::string& t, std::function<std::vector<ShopItem>()> b, std::function<int()> w, const std::string& cur);
    void Close() { open = false; }
    // trata teclado/mouse/toque; true se algo foi comprado
    bool Update(float dt);
    void Draw() const;

private:
    int sel_ = 0;
    float scroll_ = 0;
    float dragY_ = 0;
    bool dragging_ = false;
    mutable std::vector<ShopItem> cache_;
};

// menu inicial: 1 = zumbis, 2 = soldados, 3 = continuar, 4 = hospedar co-op, 5 = entrar no co-op (usa `addr`); 0 = nada escolhido ainda
int MenuUpdateDraw(bool hasSave, std::string& addr);

// Tela de roupas (desenha só a interface 2D; o personagem em 3D quem desenha é o main).
// Devolve true quando o jogador toca em SALVAR E VOLTAR. `changed` = algo mudou (precisa vestir de novo);
// `spin` = arrasto horizontal na área do personagem (para girá-lo).
bool OutfitScreenUpdateDraw(const OutfitDB& db, OutfitState& st, float& scroll, bool& changed, float& spin);
