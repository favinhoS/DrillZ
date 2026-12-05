// Carros do Drill Z (porte de mkCar / carPhys / carCollide / updCarTr do HTML original).
// Dois modelos: car1 (civil) e car2 (viatura, com sirenes). Lê assets/cars/<key>/.
#pragma once
#include <string>
#include <vector>

#include "map_sf.hpp"
#include "math3d.hpp"
#include "raylib.h"

class CarModel {
public:
    bool Load(const std::string& dir, bool police);
    void Unload();

    struct Part {
        std::string name;
        Mesh mesh{};
    };
    std::vector<Part> parts;
    Texture2D tex{};
    Material matBody{}, matGlass{}, matSirenL{}, matSirenR{};

    bool police = false;
    V3 bbMin, bbMax, seat;
    V3 wheelC[4];
    float wheelR[4] = {0, 0, 0, 0};
    V3 doorHinge[2];  // 0 = esquerda (L), 1 = direita (R)
    float hw = 1, hl = 2, zc = 0, wb = 2.5f;  // meia-largura, meio-comprimento, centro z, entre-eixos
    float vmax = 25, acc = 13;                // 25/13 civil, 21/10 viatura (como no JS)

private:
    bool loaded_ = false;
};

struct Car {
    const CarModel* model = nullptr;
    float x = 0, z = 0, y = 0, yaw = 0;
    float v = 0, steer = 0, pitch = 0, roll = 0;
    float doorA[2] = {0, 0}, doorGoal[2] = {0, 0};
    float spin[4] = {0, 0, 0, 0};
    bool occupied = false;  // o player está dentro
};

class CarSystem {
public:
    static constexpr float kDoorOpen = 1.15f;  // DOPEN do JS

    bool Load(const std::string& carsDir);  // depois de InitWindow
    void Unload();

    int Spawn(int modelIndex, float x, float z, float yaw, const MapSF& map);  // devolve o índice do carro
    int Count() const { return (int)cars_.size(); }
    Car& At(int i) { return cars_[i]; }
    const Car& At(int i) const { return cars_[i]; }

    // throttle -1..1, steer -1..1 (+ = direita), handbrake. Física + terreno + rodas + portas.
    void Step(Car& c, float dt, float throttle, float steer, bool handbrake, const MapSF& map);

    // distância do ponto à caixa do carro (carBoxD do JS); 0 = dentro
    float BoxDistance(const Car& c, float px, float pz) const;
    // ponto 3D dentro da caixa do carro (inCar do JS); usado pelas balas
    bool PointInside(const Car& c, const V3& p) const;
    // índice do carro atingido por p, ou -1
    int CarAt(const V3& p) const;
    // carro livre mais próximo a menos de maxDist metros (ignora ocupado); -1 se não houver
    int Nearest(float px, float pz, float maxDist) const;

    // espaço local do carro -> mundo (inclui pitch/roll, ordem YXZ como no JS)
    M4 BaseMatrix(const Car& c) const;
    // ponto (lx, lz) no plano do carro -> mundo (carWorld do JS)
    static void LocalXZ(const Car& c, float lx, float lz, float& ox, float& oz);

    void Draw() const;

private:
    void Collide(Car& c, const MapSF& map);
    void UpdateTerrain(Car& c, float dt, const MapSF& map);

    std::vector<CarModel> models_;
    std::vector<Car> cars_;
    bool loaded_ = false;
};
