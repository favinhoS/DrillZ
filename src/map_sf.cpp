#include "map_sf.hpp"

#include "fileio.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <sstream>

#include "raymath.h"
#include "rlgl.h"

namespace {

std::vector<uint8_t> ReadAll(const std::string& path) {
    int n = 0;
    unsigned char* d = LoadFileData(path.c_str(), &n);
    std::vector<uint8_t> v;
    if (d) {
        v.assign(d, d + n);
        UnloadFileData(d);
    }
    return v;
}

// Leitura sem problemas de alinhamento (memcpy).
template <class T>
T Rd(const std::vector<uint8_t>& v, size_t off) {
    T x{};
    if (off + sizeof(T) <= v.size()) std::memcpy(&x, v.data() + off, sizeof(T));
    return x;
}

float Clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }

}  // namespace

bool MapSF::Load(const std::string& dir) {
    Unload();
    dir_ = dir;

    // ---- meta.txt ----
    char* txt = LoadFileText((dir + "/meta.txt").c_str());
    if (!txt) {
        TraceLog(LOG_ERROR, "MapSF: meta.txt nao encontrado em %s", dir.c_str());
        return false;
    }
    std::istringstream in(txt);
    UnloadFileText(txt);
    int ntiles = 0, nbox = 0;
    std::string line;
    while (std::getline(in, line)) {
        std::istringstream ls(line);
        std::string k;
        ls >> k;
        if (k == "HX0") ls >> hx0_;
        else if (k == "HZ0") ls >> hz0_;
        else if (k == "HW") ls >> hw_;
        else if (k == "HH") ls >> hh_;
        else if (k == "nbox") ls >> nbox;
        else if (k == "ntiles") ls >> ntiles;
        else if (k == "house") ls >> house.x >> house.z >> house.hx >> house.hz >> house.y;
        else if (k == "shop") ls >> shop.x >> shop.z;
        else if (k == "pcars" || k == "stn") {
            int n = 0;
            ls >> n;
            auto& dst = (k == "pcars") ? policeCars : stations;
            for (int i = 0; i < n; i++) {
                XZ p;
                ls >> p.x >> p.z;
                dst.push_back(p);
            }
        }
    }
    if (hw_ <= 0 || hh_ <= 0) {
        TraceLog(LOG_ERROR, "MapSF: meta.txt invalido");
        return false;
    }

    // ---- altura do terreno: Int16 por pixel, delta por linha, unidade 1/32 m ----
    auto H = ReadAll(dir + "/H.bin");
    if (H.size() < size_t(hw_) * hh_ * 2) {
        TraceLog(LOG_ERROR, "MapSF: H.bin incompleto");
        return false;
    }
    heights_.assign(size_t(hw_) * hh_, 0.f);
    for (int j = 0; j < hh_; j++) {
        int acc = 0;
        for (int i = 0; i < hw_; i++) {
            acc += Rd<int16_t>(H, (size_t(j) * hw_ + i) * 2);
            heights_[size_t(j) * hw_ + i] = acc / 32.0f;
        }
    }

    // ---- flags ----
    flags_ = ReadAll(dir + "/F.bin");
    if (flags_.size() < size_t(hw_) * hh_) {
        TraceLog(LOG_ERROR, "MapSF: F.bin incompleto");
        return false;
    }

    // ---- caixas de colisão: Int32 x6, unidade 1/32 m ----
    auto B = ReadAll(dir + "/B.bin");
    boxes.clear();
    for (int i = 0; i < nbox; i++) {
        std::array<float, 6> b{};
        for (int c = 0; c < 6; c++) b[c] = Rd<int32_t>(B, (size_t(i) * 6 + c) * 4) / 32.0f;
        boxes.push_back(b);
    }

    // ---- geometria por tile ----
    auto geo = ReadAll(dir + "/geo.bin");
    auto tb = ReadAll(dir + "/tiles.bin");
    for (int t = 0; t < ntiles; t++) {
        size_t o = size_t(t) * 40;
        if (o + 40 > tb.size()) break;
        float ox = Rd<float>(tb, o), oz = Rd<float>(tb, o + 4);
        int tex = Rd<int32_t>(tb, o + 8), al = Rd<int32_t>(tb, o + 12);
        int nv = Rd<int32_t>(tb, o + 16), ni = Rd<int32_t>(tb, o + 20);
        size_t op = Rd<int32_t>(tb, o + 24), on = Rd<int32_t>(tb, o + 28);
        size_t ou = Rd<int32_t>(tb, o + 32), oi = Rd<int32_t>(tb, o + 36);
        if (nv <= 0 || ni < 3 || nv > 65535) continue;
        if (op + size_t(nv) * 6 > geo.size() || on + size_t(nv) * 4 > geo.size() ||
            ou + size_t(nv) * 8 > geo.size() || oi + size_t(ni) * 2 > geo.size())
            continue;

        Mesh m{};
        m.vertexCount = nv;
        m.triangleCount = ni / 3;
        m.vertices = (float*)MemAlloc(nv * 3 * sizeof(float));
        m.normals = (float*)MemAlloc(nv * 3 * sizeof(float));
        m.texcoords = (float*)MemAlloc(nv * 2 * sizeof(float));
        m.indices = (unsigned short*)MemAlloc(ni * sizeof(unsigned short));
        for (int k = 0; k < nv; k++) {
            m.vertices[k * 3 + 0] = ox + Rd<int16_t>(geo, op + (size_t(k) * 3 + 0) * 2) / 64.0f;
            m.vertices[k * 3 + 1] = Rd<int16_t>(geo, op + (size_t(k) * 3 + 1) * 2) / 64.0f;
            m.vertices[k * 3 + 2] = oz + Rd<int16_t>(geo, op + (size_t(k) * 3 + 2) * 2) / 64.0f;
            for (int c = 0; c < 3; c++) m.normals[k * 3 + c] = Rd<int8_t>(geo, on + size_t(k) * 4 + c) / 127.0f;
            m.texcoords[k * 2 + 0] = Rd<float>(geo, ou + (size_t(k) * 2 + 0) * 4);
            m.texcoords[k * 2 + 1] = Rd<float>(geo, ou + (size_t(k) * 2 + 1) * 4);
        }
        for (int i = 0; i < ni; i++) m.indices[i] = Rd<uint16_t>(geo, oi + size_t(i) * 2);
        UploadMesh(&m, false);

        EnsureMaterial(tex);
        tiles_.push_back(Tile{m, tex, al != 0});
    }

    BuildTerrain();
    BuildGrid();
    loaded_ = true;
    TraceLog(LOG_INFO, "MapSF: %d tiles, %d caixas, mapa %dx%d", (int)tiles_.size(), (int)boxes.size(), hw_, hh_);
    return true;
}

void MapSF::EnsureMaterial(int key) {
    if (mats_.count(key)) return;
    Material m = LoadMaterialDefault();
    if (key < 0) {
        m.maps[MATERIAL_MAP_DIFFUSE].color = Color{189, 189, 189, 255};  // 0xbdbdbd do JS
    } else {
        std::string p = dir_ + "/tex" + std::to_string(key) + ".jpg";
        if (!FileExists(p.c_str())) p = dir_ + "/tex" + std::to_string(key) + ".png";
        Texture2D tx = LoadTexture(p.c_str());
        if (tx.id > 0) {
            SetTextureWrap(tx, TEXTURE_WRAP_REPEAT);
            SetTextureFilter(tx, TEXTURE_FILTER_BILINEAR);
            m.maps[MATERIAL_MAP_DIFFUSE].texture = tx;
        }
    }
    mats_[key] = m;
}

// Terreno ao redor da cidade: grade de 4 m com cor por vértice (igual ao JS).
void MapSF::BuildTerrain() {
    const int S = 4;
    const int gw = hw_ / S, gh = hh_ / S, vw = gw + 1, vh = gh + 1;
    const int nv = vw * vh;
    Mesh m{};
    m.vertexCount = nv;
    m.triangleCount = gw * gh * 2;
    m.vertices = (float*)MemAlloc(nv * 3 * sizeof(float));
    m.normals = (float*)MemAlloc(nv * 3 * sizeof(float));
    m.texcoords = (float*)MemAlloc(nv * 2 * sizeof(float));
    m.colors = (unsigned char*)MemAlloc(nv * 4);
    m.indices = (unsigned short*)MemAlloc(gw * gh * 6 * sizeof(unsigned short));

    for (int iz = 0; iz < vh; iz++) {
        for (int ix = 0; ix < vw; ix++) {
            int k = iz * vw + ix;
            float x = hx0_ + ix * S, z = hz0_ + iz * S;
            float y = HeightAt(x, z) - 0.12f;
            float ed = std::min(std::min(x - hx0_, hx0_ + gw * S - x), std::min(z - hz0_, hz0_ + gh * S - z));
            if (ed < 16) y -= (16 - ed) * 0.5f;
            float n = std::sin(x * 0.21f) * std::cos(z * 0.17f) * 0.05f;
            float hh = Clamp01((y - 4) / 26);
            m.vertices[k * 3 + 0] = x;
            m.vertices[k * 3 + 1] = y;
            m.vertices[k * 3 + 2] = z;
            m.normals[k * 3 + 0] = 0;
            m.normals[k * 3 + 1] = 1;
            m.normals[k * 3 + 2] = 0;
            m.texcoords[k * 2 + 0] = 0;
            m.texcoords[k * 2 + 1] = 0;
            m.colors[k * 4 + 0] = (unsigned char)(Clamp01(0.34f + 0.22f * hh + n) * 255);
            m.colors[k * 4 + 1] = (unsigned char)(Clamp01(0.56f - 0.12f * hh + n) * 255);
            m.colors[k * 4 + 2] = (unsigned char)(Clamp01(0.26f + 0.02f * hh + n) * 255);
            m.colors[k * 4 + 3] = 255;
        }
    }
    int q = 0;
    for (int iz = 0; iz < gh; iz++) {
        for (int ix = 0; ix < gw; ix++) {
            unsigned short a = (unsigned short)(iz * vw + ix), b = a + 1, c = (unsigned short)(a + vw), d = c + 1;
            m.indices[q++] = a;
            m.indices[q++] = c;
            m.indices[q++] = b;
            m.indices[q++] = b;
            m.indices[q++] = c;
            m.indices[q++] = d;
        }
    }
    UploadMesh(&m, false);
    terrain_ = m;
    terrainMat_ = LoadMaterialDefault();
}

void MapSF::Unload() {
    if (loaded_) {
        for (auto& t : tiles_) UnloadMesh(t.mesh);
        UnloadMesh(terrain_);
        for (auto& kv : mats_) UnloadMaterial(kv.second);
        UnloadMaterial(terrainMat_);
    }
    tiles_.clear();
    mats_.clear();
    heights_.clear();
    flags_.clear();
    boxes.clear();
    grid_.clear();
    policeCars.clear();
    stations.clear();
    terrain_ = Mesh{};
    terrainMat_ = Material{};
    loaded_ = false;
}

void MapSF::Draw() const {
    if (!loaded_) return;
    rlDisableBackfaceCulling();  // o JS usa THREE.DoubleSide
    DrawMesh(terrain_, terrainMat_, MatrixIdentity());
    for (const auto& t : tiles_)
        if (!t.alpha) DrawMesh(t.mesh, mats_.at(t.matKey), MatrixIdentity());
    for (const auto& t : tiles_)  // TODO: alphaTest 0.45 (precisa de shader com discard)
        if (t.alpha) DrawMesh(t.mesh, mats_.at(t.matKey), MatrixIdentity());
    rlEnableBackfaceCulling();
}

float MapSF::HeightAt(float x, float z) const {
    if (heights_.empty()) return 0;
    float fx = x - hx0_ - 0.5f, fz = z - hz0_ - 0.5f;
    int ix = (int)std::floor(fx), iz = (int)std::floor(fz);
    if (ix < 0) ix = 0; else if (ix > hw_ - 2) ix = hw_ - 2;
    if (iz < 0) iz = 0; else if (iz > hh_ - 2) iz = hh_ - 2;
    float tx = Clamp01(fx - ix), tz = Clamp01(fz - iz);
    size_t k = size_t(iz) * hw_ + ix;
    const auto& H = heights_;
    return (H[k] * (1 - tx) + H[k + 1] * tx) * (1 - tz) + (H[k + hw_] * (1 - tx) + H[k + hw_ + 1] * tx) * tz;
}

uint8_t MapSF::FlagsAt(float x, float z) const {
    int ix = (int)std::floor(x - hx0_), iz = (int)std::floor(z - hz0_);
    if (ix < 0 || iz < 0 || ix >= hw_ || iz >= hh_) return 0;
    return flags_[size_t(iz) * hw_ + ix];
}

// Porte de pushK (JS): empurra o ponto para fora de cada caixa, com folga `m`.
// Caixas com y_min < -50 não colidem (flag "nc" do JS).
void MapSF::PushOut(float& x, float& z, float m) const {
    for (const auto& b : boxes) {
        if (b[4] < -50) continue;
        const float cx = b[0], cz = b[1], hx = b[2], hz = b[3];
        if (std::fabs(x - cx) > hx + m || std::fabs(z - cz) > hz + m) continue;
        float qx = std::max(cx - hx, std::min(x, cx + hx)), qz = std::max(cz - hz, std::min(z, cz + hz));
        float dx = x - qx, dz = z - qz, d2 = std::sqrt(dx * dx + dz * dz);
        if (d2 < m) {
            if (d2 > 1e-4f) {
                x = qx + dx / d2 * m;
                z = qz + dz / d2 * m;
            } else {  // ponto dentro da caixa: sai pelo lado mais próximo
                float ex = hx - std::fabs(x - cx), ez = hz - std::fabs(z - cz);
                if (ex < ez) x = cx + (x >= cx ? 1 : -1) * (hx + m);
                else z = cz + (z >= cz ? 1 : -1) * (hz + m);
            }
        }
    }
}

void MapSF::ClampToBounds(float& x, float& z) const {
    if (x < X0 + 1) x = X0 + 1; else if (x > X1 - 1) x = X1 - 1;
    if (z < Z0 + 1) z = Z0 + 1; else if (z > Z1 - 1) z = Z1 - 1;
}

bool MapSF::IsFree(float x, float z, float r) const {
    if (!Inside(x, z)) return false;
    for (const auto& b : boxes) {
        if (b[4] < -50) continue;
        float dx = std::max(std::fabs(x - b[0]) - b[2], 0.0f), dz = std::max(std::fabs(z - b[1]) - b[3], 0.0f);
        if (dx * dx + dz * dz < r * r) return false;
    }
    return true;
}

bool MapSF::FindNear(float x, float z, float r, float rmax, float& ox, float& oz) const {
    for (float d = 0; d <= rmax; d += 1.5f) {
        for (float a = 0; a < 6.28f; a += 0.4f) {
            float px = x + std::sin(a) * d, pz = z + std::cos(a) * d;
            if (IsFree(px, pz, r)) { ox = px; oz = pz; return true; }
        }
    }
    return false;
}

void MapSF::BuildGrid() {
    gcx_ = (int)std::ceil((X1 - X0 + 40) / kCell);
    gcz_ = (int)std::ceil((Z1 - Z0 + 40) / kCell);
    grid_.assign(size_t(gcx_) * gcz_, {});
    for (size_t i = 0; i < boxes.size(); i++) {
        const auto& b = boxes[i];
        if (b[4] < -50) continue;
        int x0 = (int)std::floor((b[0] - b[2] - (X0 - 20)) / kCell), x1 = (int)std::floor((b[0] + b[2] - (X0 - 20)) / kCell);
        int z0 = (int)std::floor((b[1] - b[3] - (Z0 - 20)) / kCell), z1 = (int)std::floor((b[1] + b[3] - (Z0 - 20)) / kCell);
        x0 = std::max(0, x0); z0 = std::max(0, z0); x1 = std::min(gcx_ - 1, x1); z1 = std::min(gcz_ - 1, z1);
        for (int cz = z0; cz <= z1; cz++)
            for (int cx = x0; cx <= x1; cx++) grid_[size_t(cz) * gcx_ + cx].push_back((int)i);
    }
}

bool MapSF::PointInBox(float x, float y, float z) const {
    int cx = (int)std::floor((x - (X0 - 20)) / kCell), cz = (int)std::floor((z - (Z0 - 20)) / kCell);
    if (cx < 0 || cz < 0 || cx >= gcx_ || cz >= gcz_) return false;
    for (int i : grid_[size_t(cz) * gcx_ + cx]) {
        const auto& b = boxes[i];
        if (std::fabs(x - b[0]) < b[2] && std::fabs(z - b[1]) < b[3] && y > b[4] && y < b[5]) return true;
    }
    return false;
}
