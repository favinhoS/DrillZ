#include "vehicle.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>

#include "fileio.hpp"
#include "raymath.h"
#include "rlgl.h"

namespace {

// M4 (coluna-principal) -> Matrix do raylib. Os campos mK do raylib seguem o mesmo índice K = coluna*4 + linha.
Matrix ToRay(const M4& a) {
    Matrix r;
    r.m0 = a.m[0];   r.m1 = a.m[1];   r.m2 = a.m[2];   r.m3 = a.m[3];
    r.m4 = a.m[4];   r.m5 = a.m[5];   r.m6 = a.m[6];   r.m7 = a.m[7];
    r.m8 = a.m[8];   r.m9 = a.m[9];   r.m10 = a.m[10]; r.m11 = a.m[11];
    r.m12 = a.m[12]; r.m13 = a.m[13]; r.m14 = a.m[14]; r.m15 = a.m[15];
    return r;
}

// Peça: int32 nv, ni; float pos[nv*3]; float nor[nv*3]; float uv[nv*2]; uint16 idx[ni]
bool LoadPart(const std::string& path, Mesh& out) {
    auto b = ReadAllBytes(path);
    if (b.size() < 8) return false;
    int nv = ReadAt<int32_t>(b, 0), ni = ReadAt<int32_t>(b, 4);
    if (nv <= 0 || ni < 3 || nv > 65535 || b.size() < size_t(8 + nv * 32 + ni * 2)) return false;
    Mesh m{};
    m.vertexCount = nv;
    m.triangleCount = ni / 3;
    m.vertices = (float*)MemAlloc(nv * 3 * sizeof(float));
    m.normals = (float*)MemAlloc(nv * 3 * sizeof(float));
    m.texcoords = (float*)MemAlloc(nv * 2 * sizeof(float));
    m.indices = (unsigned short*)MemAlloc(ni * sizeof(unsigned short));
    size_t o = 8;
    for (int i = 0; i < nv * 3; i++) m.vertices[i] = ReadAt<float>(b, o + size_t(i) * 4);
    o += size_t(nv) * 12;
    for (int i = 0; i < nv * 3; i++) m.normals[i] = ReadAt<float>(b, o + size_t(i) * 4);
    o += size_t(nv) * 12;
    for (int i = 0; i < nv * 2; i++) m.texcoords[i] = ReadAt<float>(b, o + size_t(i) * 4);
    // No JS a textura do carro usa flipY = true (padrão do THREE.Texture); no raylib v=0 é o topo da imagem.
    for (int i = 0; i < nv; i++) m.texcoords[i * 2 + 1] = 1.0f - m.texcoords[i * 2 + 1];
    o += size_t(nv) * 8;
    for (int i = 0; i < ni; i++) m.indices[i] = ReadAt<uint16_t>(b, o + size_t(i) * 2);
    UploadMesh(&m, false);
    out = m;
    return true;
}

}  // namespace

// ============================== CarModel ==============================

bool CarModel::Load(const std::string& dir, bool isPolice) {
    Unload();
    police = isPolice;
    auto lines = ReadLines(dir + "/car.txt");
    if (lines.empty()) {
        TraceLog(LOG_ERROR, "CarModel: car.txt nao encontrado em %s", dir.c_str());
        return false;
    }
    std::vector<std::string> names;
    int nw = 0;
    for (const auto& l : lines) {
        std::istringstream ls(l);
        std::string k;
        ls >> k;
        if (k == "bb") ls >> bbMin.x >> bbMin.y >> bbMin.z >> bbMax.x >> bbMax.y >> bbMax.z;
        else if (k == "seat") ls >> seat.x >> seat.y >> seat.z;
        else if (k == "wheel" && nw < 4) { ls >> wheelC[nw].x >> wheelC[nw].y >> wheelC[nw].z >> wheelR[nw]; nw++; }
        else if (k == "door") { std::string s; ls >> s; int i = (s == "L") ? 0 : 1; ls >> doorHinge[i].x >> doorHinge[i].y >> doorHinge[i].z; }
        else if (k == "parts") { std::string n; while (ls >> n) names.push_back(n); }
    }
    if (nw != 4 || names.empty()) { TraceLog(LOG_ERROR, "CarModel: car.txt invalido"); return false; }

    hw = bbMax.x + 0.02f;
    hl = (bbMax.z - bbMin.z) / 2;
    zc = (bbMax.z + bbMin.z) / 2;
    wb = std::fabs(wheelC[0].z - wheelC[1].z);
    vmax = police ? 21.f : 25.f;
    acc = police ? 10.f : 13.f;

    for (const auto& n : names) {
        Part p;
        p.name = n;
        if (!LoadPart(dir + "/part_" + n + ".bin", p.mesh)) { TraceLog(LOG_ERROR, "CarModel: falha em %s", n.c_str()); continue; }
        parts.push_back(p);
    }

    matBody = LoadMaterialDefault();
    tex = LoadTexture((dir + "/tex.png").c_str());
    if (tex.id > 0) {
        SetTextureFilter(tex, TEXTURE_FILTER_POINT);  // o JS usa NearestFilter
        matBody.maps[MATERIAL_MAP_DIFFUSE].texture = tex;
    }
    matGlass = LoadMaterialDefault();
    matGlass.maps[MATERIAL_MAP_DIFFUSE].color = Color{169, 207, 224, 107};  // 0xa9cfe0, opacidade .42
    matSirenL = LoadMaterialDefault();
    matSirenL.maps[MATERIAL_MAP_DIFFUSE].color = Color{0x55, 0x00, 0x00, 255};
    matSirenR = LoadMaterialDefault();
    matSirenR.maps[MATERIAL_MAP_DIFFUSE].color = Color{0x00, 0x10, 0x3a, 255};
    loaded_ = true;
    return true;
}

void CarModel::Unload() {
    if (loaded_) {
        for (auto& p : parts) UnloadMesh(p.mesh);
        matBody.maps[MATERIAL_MAP_DIFFUSE].texture.id = 0;  // textura descarregada abaixo
        UnloadMaterial(matBody);
        UnloadTexture(tex);
        UnloadMaterial(matGlass);
        UnloadMaterial(matSirenL);
        UnloadMaterial(matSirenR);
    }
    parts.clear();
    loaded_ = false;
}

// ============================== CarSystem ==============================

bool CarSystem::Load(const std::string& carsDir) {
    Unload();
    models_.resize(2);  // tamanho final fixo: os ponteiros dos carros apontam para cá
    if (!models_[0].Load(carsDir + "/car1", false)) return false;
    if (!models_[1].Load(carsDir + "/car2", true)) return false;
    loaded_ = true;
    return true;
}

void CarSystem::Unload() {
    for (auto& m : models_) m.Unload();
    models_.clear();
    cars_.clear();
    loaded_ = false;
}

int CarSystem::Spawn(int modelIndex, float x, float z, float yaw, const MapSF& map) {
    if (!loaded_ || modelIndex < 0 || modelIndex >= (int)models_.size()) return -1;
    Car c;
    c.model = &models_[modelIndex];
    c.x = x;
    c.z = z;
    c.yaw = yaw;
    c.y = map.HeightAt(x, z);
    cars_.push_back(c);
    return (int)cars_.size() - 1;
}

void CarSystem::LocalXZ(const Car& c, float lx, float lz, float& ox, float& oz) {
    float s = std::sin(c.yaw), co = std::cos(c.yaw);
    ox = c.x + lx * co + lz * s;
    oz = c.z - lx * s + lz * co;
}

float CarSystem::BoxDistance(const Car& c, float px, float pz) const {
    float s = std::sin(c.yaw), co = std::cos(c.yaw);
    float dx = px - c.x, dz = pz - c.z;
    float lx = dx * co - dz * s, lz = dx * s + dz * co;  // inverso de LocalXZ
    float ax = std::max(std::fabs(lx) - c.model->hw, 0.f);
    float az = std::max(std::fabs(lz - c.model->zc) - c.model->hl, 0.f);
    return std::sqrt(ax * ax + az * az);
}

bool CarSystem::PointInside(const Car& c, const V3& p) const {
    float s = std::sin(c.yaw), co = std::cos(c.yaw);
    float dx = p.x - c.x, dz = p.z - c.z;
    float lx = dx * co - dz * s, lz = dx * s + dz * co;
    return std::fabs(lx) < c.model->hw && std::fabs(lz - c.model->zc) < c.model->hl && p.y > c.y + c.model->bbMin.y * 0.5f &&
           p.y < c.y + c.model->bbMax.y;
}

int CarSystem::CarAt(const V3& p) const {
    for (int i = 0; i < (int)cars_.size(); i++)
        if (PointInside(cars_[i], p)) return i;
    return -1;
}

int CarSystem::Nearest(float px, float pz, float maxDist) const {
    int best = -1;
    float bd = maxDist;
    for (int i = 0; i < (int)cars_.size(); i++) {
        if (cars_[i].occupied) continue;
        float d = BoxDistance(cars_[i], px, pz);
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}

M4 CarSystem::BaseMatrix(const Car& c) const {
    // three.js: rotation.order = 'YXZ'  ->  R = Ry(yaw) * Rx(pitch) * Rz(roll)
    M4 r = M4Mul(M4RotY(c.yaw), M4Mul(M4RotX(c.pitch), M4RotZ(c.roll)));
    return M4Mul(M4Translate({c.x, c.y, c.z}), r);
}

// Porte de carCollide: três círculos ao longo do carro empurrados para fora das caixas do mapa.
void CarSystem::Collide(Car& c, const MapSF& map) {
    static const float CZ[3] = {-1.35f, 0.0f, 1.45f};
    bool hit = false;
    float sx = 0, sz = 0;
    for (int s = 0; s < 3; s++) {
        float px, pz;
        LocalXZ(c, 0, CZ[s], px, pz);
        float ox = px, oz = pz;
        map.PushOut(px, pz, 1.0f);
        float dx = px - ox, dz = pz - oz;
        if (dx != 0 || dz != 0) {
            c.x += dx;
            c.z += dz;
            sx += dx;
            sz += dz;
            hit = true;
        }
    }
    if (hit) {
        float sl = std::sqrt(sx * sx + sz * sz);
        if (sl > 0) {
            float cf = std::fabs((-sx * std::sin(c.yaw) - sz * std::cos(c.yaw)) / sl);  // quão de frente foi a batida
            c.v *= 1 - 0.7f * cf;
        }
    }
}

// Porte de updCarTr (sem efeitos de explosão): acompanha o relevo com pitch, roll e altura.
void CarSystem::UpdateTerrain(Car& c, float dt, const MapSF& map) {
    const float hw2 = 0.7f, hz = c.model->wb / 2;
    float px, pz;
    LocalXZ(c, -hw2, -hz, px, pz); float a = map.HeightAt(px, pz);
    LocalXZ(c, hw2, -hz, px, pz);  float b = map.HeightAt(px, pz);
    LocalXZ(c, -hw2, hz, px, pz);  float d = map.HeightAt(px, pz);
    LocalXZ(c, hw2, hz, px, pz);   float e = map.HeightAt(px, pz);
    float fr = (a + b) / 2, rr = (d + e) / 2, lf = (a + d) / 2, rt = (b + e) / 2;
    float k = std::min(1.f, dt * 10.f);
    c.pitch += (std::atan2(fr - rr, c.model->wb) - c.pitch) * k;
    c.roll += (std::atan2(rt - lf, hw2 * 2) - c.roll) * k;
    c.y += ((fr + rr) / 2 - c.y) * std::min(1.f, dt * 14.f);
}

// Porte de carPhys.
void CarSystem::Step(Car& c, float dt, float th, float st, bool hb, const MapSF& map) {
    dt = std::min(0.1f, std::max(0.0001f, dt));
    const CarModel& M = *c.model;
    float v = c.v, ab = std::fabs(v);
    if (th > 0.05f) {
        if (v < -0.3f) v += 30 * dt;
        else v += th * M.acc * dt * std::max(0.12f, 1 - v / M.vmax);
    } else if (th < -0.05f) {
        if (v > 0.3f) v -= 30 * dt;
        else v -= (-th) * 10 * dt * std::max(0.15f, 1 - (-v) / 8);
    } else if (!hb) {
        v -= v * std::min(1.f, 0.7f * dt);
        if (std::fabs(v) < 0.12f) v = 0;
    }
    if (hb) {
        float dd = 32 * dt;
        if (v > dd) v -= dd;
        else if (v < -dd) v += dd;
        else v = 0;
    }
    v -= std::sin(c.pitch) * 9.8f * dt * 0.7f;
    v = std::max(-8.f, std::min(M.vmax, v));
    float sm = 0.58f / (1 + ab * 0.14f);
    c.steer += (-st * sm - c.steer) * std::min(1.f, dt * 8);
    c.yaw += v / M.wb * std::tan(c.steer) * dt;
    c.v = v;
    c.x += -std::sin(c.yaw) * v * dt;
    c.z += -std::cos(c.yaw) * v * dt;
    Collide(c, map);
    float cx0 = c.x, cz0 = c.z;
    map.ClampToBounds(c.x, c.z);
    if (cx0 != c.x || cz0 != c.z) c.v *= 1 - std::min(1.f, dt * 7);

    UpdateTerrain(c, dt, map);
    for (int j = 0; j < 4; j++) c.spin[j] -= c.v * dt / M.wheelR[j];  // giro das rodas
    for (int s = 0; s < 2; s++) c.doorA[s] += (c.doorGoal[s] - c.doorA[s]) * std::min(1.f, dt * 6.f);
}

void CarSystem::Draw() const {
    if (!loaded_) return;
    rlDisableBackfaceCulling();  // DoubleSide no JS
    for (int pass = 0; pass < 2; pass++) {  // 0 = opacas, 1 = vidros (translúcidos, sem escrever profundidade)
        if (pass == 1) rlDisableDepthMask();
        for (const Car& c : cars_) {
            const CarModel& M = *c.model;
            const M4 base = BaseMatrix(c);
            for (const auto& p : M.parts) {
                const std::string& n = p.name;
                bool glass = !n.empty() && n.back() == 'G';
                if ((pass == 1) != glass) continue;
                M4 t = base;
                const Material* mat = &M.matBody;
                if (n == "bodyG" || n == "doorLG" || n == "doorRG") mat = &M.matGlass;
                if (n == "sirenL") mat = &M.matSirenL;
                if (n == "sirenR") mat = &M.matSirenR;
                if (n == "doorL" || n == "doorLG") t = M4Mul(base, M4Mul(M4Translate(M.doorHinge[0]), M4RotY(-c.doorA[0])));
                else if (n == "doorR" || n == "doorRG") t = M4Mul(base, M4Mul(M4Translate(M.doorHinge[1]), M4RotY(c.doorA[1])));
                else if (n.compare(0, 5, "wheel") == 0 && n.size() == 6) {
                    int j = n[5] - '0';
                    if (j < 0 || j > 3) continue;
                    M4 w = M4Mul(base, M4Translate(M.wheelC[j]));
                    if (M.wheelC[j].z < 0) w = M4Mul(w, M4RotY(c.steer));  // rodas dianteiras esterçam
                    t = M4Mul(w, M4RotX(c.spin[j]));
                }
                DrawMesh(p.mesh, *mat, ToRay(t));
            }
        }
        if (pass == 1) rlEnableDepthMask();
    }
    rlEnableBackfaceCulling();
}
