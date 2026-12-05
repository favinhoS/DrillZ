// Navegação de pessoas a pé (zumbis, depois policiais): porte de pnBuild/pnLos/pnPath do JS.
// Grade de 0,6 m com as caixas do mapa (as elevadas, "hi", não bloqueiam quem anda no chão) e A* com suavização.
#pragma once
#include <cstdint>
#include <vector>

#include "map_sf.hpp"

class PeopleNav {
public:
    static constexpr float kS = 0.6f, kO = -330.0f, kR = 0.42f;
    static constexpr int kN = 1100;

    void Build(const MapSF& map);
    bool built() const { return !b_.empty(); }
    bool Blocked(float x, float z) const;
    bool Los(float ax, float az, float bx, float bz) const;
    // rota suavizada de (x0,z0) até (x1,z1); false se não houver rota nenhuma
    bool Path(float x0, float z0, float x1, float z1, std::vector<XZ>& out);

    const std::vector<int>& walkIdx() const { return walk_; }  // caixas que bloqueiam no chão (para achar cobertura)

    // caixas que bloqueiam no chão (não "hi"), em grade de 8 m
    void PushOut(float& x, float& z, float margin) const;  // pushK do JS
    bool NearBox(float x, float z, float margin) const;    // dk(k,x,z) < margin

private:
    int C(float v) const;
    std::vector<uint8_t> b_, c_, d_;
    std::vector<float> g_;
    std::vector<int> pr_, vis_, cl_;
    int stamp_ = 0;
    const MapSF* map_ = nullptr;
    std::vector<int> walk_;  // índices das caixas não elevadas
    static constexpr float kCell = 8.0f;
    int gcn_ = 0;
    std::vector<std::vector<int>> grid_;
};
