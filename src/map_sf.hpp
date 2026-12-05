// Mapa "São Francisco" do Drill Z (porte do trecho `var SF=(function(){...})` do HTML original).
// Lê os arquivos gerados por tools/extract_assets.py em assets/map_sf/.
#pragma once
#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "raylib.h"

struct XZ {
    float x = 0, z = 0;
};

struct HousePOI {
    float x = 0, z = 0, hx = 0, hz = 0, y = 0;
};

class MapSF {
public:
    // Precisa ser chamado DEPOIS de InitWindow (cria texturas/malhas na GPU).
    bool Load(const std::string& dir);
    void Unload();
    void Draw() const;

    // Altura do terreno em (x,z), interpolação bilinear (igual a gh0 do JS).
    float HeightAt(float x, float z) const;
    // Flags do mapa: bit0 = andável, bit1 = rua, bit2 = calçada, bit3 = dentro da cidade.
    uint8_t FlagsAt(float x, float z) const;
    bool Inside(float x, float z) const { return (FlagsAt(x, z) & 8) != 0; }
    bool OnRoad(float x, float z) const { return (FlagsAt(x, z) & 2) != 0; }

    // Empurra (x,z) para fora das caixas de colisão (igual a pushK do JS) e mantém dentro dos limites.
    void PushOut(float& x, float& z, float margin) const;
    void ClampToBounds(float& x, float& z) const;

    // true se (x,z) está dentro da cidade e a pelo menos `r` metros de qualquer caixa (igual a free() do JS).
    bool IsFree(float x, float z, float r) const;
    // Ponto livre mais próximo de (x,z), em espiral (igual a SF.near do JS). false se não achar até `rmax`.
    bool FindNear(float x, float z, float r, float rmax, float& ox, float& oz) const;

    // Pontos de interesse
    HousePOI house;
    XZ shop;
    std::vector<XZ> policeCars;
    std::vector<XZ> stations;

    // true se o ponto 3D está dentro de alguma caixa (hitK do JS; usado pelas balas). Usa grade espacial.
    bool PointInBox(float x, float y, float z) const;

    // Caixas de colisão: {cx, cz, meio-x, meio-z, y_min, y_max} em metros.
    std::vector<std::array<float, 6>> boxes;

    // Limites jogáveis (iguais a X0/X1/Z0/Z1 do JS).
    static constexpr float X0 = -216, X1 = 216, Z0 = -312, Z1 = 312;

private:
    struct Tile {
        Mesh mesh;
        int matKey;  // -1 = sem textura (cinza); >=0 = índice texN
        bool alpha;
    };

    void BuildTerrain();
    void EnsureMaterial(int key);

    std::string dir_;
    int hw_ = 0, hh_ = 0;
    float hx0_ = 0, hz0_ = 0;
    std::vector<float> heights_;
    std::vector<uint8_t> flags_;
    std::vector<Tile> tiles_;
    std::map<int, Material> mats_;
    Mesh terrain_{};
    Material terrainMat_{};
    bool loaded_ = false;

    // grade de 16 m com os índices das caixas que tocam cada célula
    static constexpr float kCell = 16.0f;
    int gcx_ = 0, gcz_ = 0;
    std::vector<std::vector<int>> grid_;
    void BuildGrid();
};
