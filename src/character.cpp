#include "character.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include <cstdio>
#include <cstring>

#include "fileio.hpp"
#include "minijson.hpp"
#include "raymath.h"
#include "rlgl.h"

namespace {

// Amostra uma trilha (interpolação linear; slerp para quaternions) no instante `time`.
void SampleTrack(const std::vector<float>& times, const std::vector<float>& vals, int kind, float time, float* out) {
    const int stride = kind ? 4 : 3;
    const int nk = (int)times.size();
    if (nk == 0) return;
    auto copyKey = [&](int k) {
        for (int c = 0; c < stride; c++) out[c] = vals[k * stride + c];
    };
    if (nk == 1 || time <= times.front()) { copyKey(0); return; }
    if (time >= times.back()) { copyKey(nk - 1); return; }
    int i = int(std::upper_bound(times.begin(), times.end(), time) - times.begin());  // times[i-1] <= time < times[i]
    float span = times[i] - times[i - 1];
    float a = span > 1e-8f ? (time - times[i - 1]) / span : 0.f;
    if (kind == 0) {
        for (int c = 0; c < 3; c++) out[c] = vals[(i - 1) * 3 + c] * (1 - a) + vals[i * 3 + c] * a;
    } else {
        Q4 q0{vals[(i - 1) * 4], vals[(i - 1) * 4 + 1], vals[(i - 1) * 4 + 2], vals[(i - 1) * 4 + 3]};
        Q4 q1{vals[i * 4], vals[i * 4 + 1], vals[i * 4 + 2], vals[i * 4 + 3]};
        Q4 q = QSlerp(q0, q1, a);
        out[0] = q.x; out[1] = q.y; out[2] = q.z; out[3] = q.w;
    }
}

}  // namespace

bool Character::Load(const std::string& dir, const std::string& meshDir) {
    Unload();
    const std::string md = meshDir.empty() ? dir : meshDir;  // malhas/texturas (esqueleto e clips sempre de dir)
    const bool custom = !meshDir.empty();               // modelo alternativo (ex.: policial): sem corpo/roupas do CJ

    // ---------- esqueleto ----------
    auto sk = ReadAllBytes(dir + "/skeleton.bin");
    if (sk.size() < 8) { TraceLog(LOG_ERROR, "Character: skeleton.bin nao encontrado em %s", dir.c_str()); return false; }
    int nn = ReadAt<int32_t>(sk, 0), nj = ReadAt<int32_t>(sk, 4);
    if (nn <= 0 || nj <= 0 || sk.size() < size_t(8 + nn * 44 + nj * 4 + nj * 64)) {
        TraceLog(LOG_ERROR, "Character: skeleton.bin invalido");
        return false;
    }
    size_t off = 8;
    nodes_.resize(nn);
    for (int i = 0; i < nn; i++) {
        Node& n = nodes_[i];
        n.parent = ReadAt<int32_t>(sk, off);
        n.t = {ReadAt<float>(sk, off + 4), ReadAt<float>(sk, off + 8), ReadAt<float>(sk, off + 12)};
        n.r = {ReadAt<float>(sk, off + 16), ReadAt<float>(sk, off + 20), ReadAt<float>(sk, off + 24), ReadAt<float>(sk, off + 28)};
        n.s = {ReadAt<float>(sk, off + 32), ReadAt<float>(sk, off + 36), ReadAt<float>(sk, off + 40)};
        off += 44;
    }
    joints_.resize(nj);
    for (int j = 0; j < nj; j++) joints_[j] = ReadAt<int32_t>(sk, off + size_t(j) * 4);
    off += size_t(nj) * 4;
    ibm_.resize(nj);
    for (int j = 0; j < nj; j++)
        for (int k = 0; k < 16; k++) ibm_[j].m[k] = ReadAt<float>(sk, off + (size_t(j) * 16 + k) * 4);
    names_ = ReadLines(dir + "/skeleton.txt");
    hips_ = NodeByName("Hips");
    world_.assign(nn, M4Identity());
    jointM_.assign(nj, M4Identity());
    localT_.resize(nn);
    localQ_.resize(nn);

    // ---------- clips ----------
    for (const auto& name : ReadLines(dir + "/clips.txt")) {
        auto b = ReadAllBytes(dir + "/clips/" + name + ".bin");
        if (b.size() < 8) continue;
        Clip c;
        c.name = name;
        c.dur = ReadAt<float>(b, 0);
        int ntr = ReadAt<int32_t>(b, 4);
        size_t o = 8;
        for (int t = 0; t < ntr; t++) {
            Track tr;
            tr.node = ReadAt<int32_t>(b, o);
            tr.kind = ReadAt<int32_t>(b, o + 4);
            int nk = ReadAt<int32_t>(b, o + 8);
            o += 12;
            int stride = tr.kind ? 4 : 3;
            if (nk < 0 || o + size_t(nk) * 4 * (1 + stride) > b.size()) break;
            tr.times.resize(nk);
            tr.vals.resize(size_t(nk) * stride);
            for (int k = 0; k < nk; k++) tr.times[k] = ReadAt<float>(b, o + size_t(k) * 4);
            o += size_t(nk) * 4;
            for (size_t k = 0; k < tr.vals.size(); k++) tr.vals[k] = ReadAt<float>(b, o + k * 4);
            o += tr.vals.size() * 4;
            c.tracks.push_back(std::move(tr));
        }
        clips_.push_back(std::move(c));
    }

    // ---------- malhas + texturas ----------
    int nmeshes = 0;
    for (const auto& l : ReadLines(md + "/player.txt")) {
        if (l.rfind("nmeshes ", 0) == 0) nmeshes = std::atoi(l.c_str() + 8);
    }
    meshes_.resize(nmeshes);
    for (int i = 0; i < nmeshes; i++) {
        auto b = ReadAllBytes(md + "/mesh" + std::to_string(i) + ".bin");
        SkinMesh& sm = meshes_[i];
        sm.nv = ReadAt<int32_t>(b, 0);
        sm.ni = ReadAt<int32_t>(b, 4);
        int texIdx = ReadAt<int32_t>(b, 8);
        const int nv = sm.nv, ni = sm.ni;
        if (nv <= 0 || ni < 3 || b.size() < size_t(12 + nv * (12 + 12 + 8 + 4 + 16) + ni * 2)) {
            TraceLog(LOG_ERROR, "Character: mesh%d.bin invalido", i);
            return false;
        }
        size_t p = 12;
        sm.pos.resize(nv * 3);
        for (int k = 0; k < nv * 3; k++) sm.pos[k] = ReadAt<float>(b, p + size_t(k) * 4);
        p += size_t(nv) * 12;
        sm.nor.resize(nv * 3);
        for (int k = 0; k < nv * 3; k++) sm.nor[k] = ReadAt<float>(b, p + size_t(k) * 4);
        p += size_t(nv) * 12;
        size_t uvOff = p;
        p += size_t(nv) * 8;
        sm.jnt.assign(b.begin() + p, b.begin() + p + size_t(nv) * 4);
        p += size_t(nv) * 4;
        sm.wgt.resize(nv * 4);
        for (int k = 0; k < nv * 4; k++) sm.wgt[k] = ReadAt<float>(b, p + size_t(k) * 4);
        p += size_t(nv) * 16;
        size_t idxOff = p;

        Mesh m{};
        m.vertexCount = nv;
        m.triangleCount = ni / 3;
        m.vertices = (float*)MemAlloc(nv * 3 * sizeof(float));
        m.normals = (float*)MemAlloc(nv * 3 * sizeof(float));
        m.texcoords = (float*)MemAlloc(nv * 2 * sizeof(float));
        m.colors = (unsigned char*)MemAlloc(nv * 4);
        m.indices = (unsigned short*)MemAlloc(ni * sizeof(unsigned short));
        std::memcpy(m.vertices, sm.pos.data(), nv * 3 * sizeof(float));
        std::memcpy(m.normals, sm.nor.data(), nv * 3 * sizeof(float));
        for (int k = 0; k < nv * 2; k++) m.texcoords[k] = ReadAt<float>(b, uvOff + size_t(k) * 4);
        std::memset(m.colors, 255, nv * 4);
        for (int k = 0; k < ni; k++) m.indices[k] = ReadAt<uint16_t>(b, idxOff + size_t(k) * 2);
        UploadMesh(&m, true);  // dinâmica: reescrita todo quadro
        sm.mesh = m;

        sm.mat = LoadMaterialDefault();
        sm.tex = LoadTexture((md + "/tex" + std::to_string(texIdx) + ".png").c_str());
        if (sm.tex.id > 0) {
            SetTextureWrap(sm.tex, TEXTURE_WRAP_REPEAT);
            SetTextureFilter(sm.tex, TEXTURE_FILTER_BILINEAR);
            sm.mat.maps[MATERIAL_MAP_DIFFUSE].texture = sm.tex;
        }
        sm.outP.resize(nv * 3);
        sm.outN.resize(nv * 3);
        sm.outC.resize(nv * 4);
        // malhas do corpo: 0 torso(+braços+mãos), 1 cabeça, 2 sapatos, 3 pernas
        static const int kBodyOf[4] = {0, 3, 4, 5};
        if (!custom && i < 4) sm.body = kBodyOf[i];
        if (!custom && i < 2) {
            // corpo e cabeça: guarda a imagem original (RGBA) para trocar o tom de pele depois (UpdateTexture precisa de RGBA)
            Image img = LoadImage((md + "/tex" + std::to_string(texIdx) + ".png").c_str());
            if (img.data) {
                ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
                Texture2D t2 = LoadTextureFromImage(img);
                if (t2.id > 0) {
                    UnloadTexture(sm.tex);
                    sm.tex = t2;
                    SetTextureWrap(sm.tex, TEXTURE_WRAP_REPEAT);
                    SetTextureFilter(sm.tex, TEXTURE_FILTER_BILINEAR);
                    sm.mat.maps[MATERIAL_MAP_DIFFUSE].texture = sm.tex;
                }
                (i == 0 ? bodyBase_ : headBase_) = img;
            }
        }
    }
    if (!custom) SplitBody();
    {   // textura branca 1x1 para as peças de cor lisa
        unsigned char* px = (unsigned char*)MemAlloc(4);
        px[0] = px[1] = px[2] = px[3] = 255;
        Image wi{};
        wi.data = px; wi.width = 1; wi.height = 1; wi.mipmaps = 1; wi.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
        whiteTex_ = LoadTextureFromImage(wi);
        UnloadImage(wi);
    }
    {   // shader que descarta texels transparentes (alphaTest do three.js); se falhar, usa mistura normal
#if defined(PLATFORM_ANDROID)
        const char* vs =
            "#version 100\nattribute vec3 vertexPosition;attribute vec2 vertexTexCoord;attribute vec4 vertexColor;\n"
            "uniform mat4 mvp;varying vec2 fragTexCoord;varying vec4 fragColor;\n"
            "void main(){fragTexCoord=vertexTexCoord;fragColor=vertexColor;gl_Position=mvp*vec4(vertexPosition,1.0);}\n";
        const char* fs =
            "#version 100\nprecision mediump float;varying vec2 fragTexCoord;varying vec4 fragColor;\n"
            "uniform sampler2D texture0;uniform vec4 colDiffuse;\n"
            "void main(){vec4 t=texture2D(texture0,fragTexCoord);if(t.a<0.5)discard;gl_FragColor=vec4(t.rgb*colDiffuse.rgb*fragColor.rgb,1.0);}\n";
#else
        const char* vs =
            "#version 330\nin vec3 vertexPosition;in vec2 vertexTexCoord;in vec4 vertexColor;\n"
            "uniform mat4 mvp;out vec2 fragTexCoord;out vec4 fragColor;\n"
            "void main(){fragTexCoord=vertexTexCoord;fragColor=vertexColor;gl_Position=mvp*vec4(vertexPosition,1.0);}\n";
        const char* fs =
            "#version 330\nin vec2 fragTexCoord;in vec4 fragColor;uniform sampler2D texture0;uniform vec4 colDiffuse;out vec4 finalColor;\n"
            "void main(){vec4 t=texture(texture0,fragTexCoord);if(t.a<0.5)discard;finalColor=vec4(t.rgb*colDiffuse.rgb*fragColor.rgb,1.0);}\n";
#endif
        alphaShader_ = LoadShaderFromMemory(vs, fs);
        haveAlphaShader_ = alphaShader_.id > 0;
    }

    loaded_ = true;
    TraceLog(LOG_INFO, "Character: %d ossos, %d juntas, %d clips, %d malhas", nn, nj, (int)clips_.size(), nmeshes);
    return true;
}

void Character::Unload() {
    if (loaded_) {
        ClearExtras();
        for (auto& kv : texCache_) UnloadTexture(kv.second);
        texCache_.clear();
        for (auto& sm : meshes_) {
            UnloadMesh(sm.mesh);
            sm.mat.maps[MATERIAL_MAP_DIFFUSE].texture.id = 0;  // a textura é descarregada abaixo, uma vez só
            UnloadMaterial(sm.mat);
            UnloadTexture(sm.tex);
        }
        if (whiteTex_.id > 0) UnloadTexture(whiteTex_);
        whiteTex_ = Texture2D{};
        if (haveAlphaShader_) UnloadShader(alphaShader_);
        haveAlphaShader_ = false;
        if (bodyBase_.data) UnloadImage(bodyBase_);
        if (headBase_.data) UnloadImage(headBase_);
        bodyBase_ = Image{};
        headBase_ = Image{};
    }
    meshes_.clear();
    clips_.clear();
    nodes_.clear();
    names_.clear();
    joints_.clear();
    ibm_.clear();
    world_.clear();
    jointM_.clear();
    loaded_ = false;
}

int Character::ClipIndex(const std::string& name) const {
    for (size_t i = 0; i < clips_.size(); i++)
        if (clips_[i].name == name) return (int)i;
    return -1;
}

int Character::NodeByName(const std::string& name) const {
    for (size_t i = 0; i < names_.size(); i++)
        if (names_[i] == name) return (int)i;
    return -1;
}

V3 Character::NodeWorldPos(int node, const V3& pos, float yaw, float scaleMul) const {
    if (node < 0 || node >= (int)world_.size()) return pos;
    const M4& w = world_[node];
    const float sc = kScale * scaleMul, th = yaw + kPi, cs = std::cos(th), sn = std::sin(th);
    float x = w.m[12] * sc, y = w.m[13] * sc, z = w.m[14] * sc;
    return {x * cs + z * sn + pos.x, y + pos.y, -x * sn + z * cs + pos.z};
}

void Character::ComputeWorld() {
    for (size_t i = 0; i < nodes_.size(); i++) {
        M4 local = M4FromTRS(localT_[i], localQ_[i], nodes_[i].s);
        int p = nodes_[i].parent;
        world_[i] = (p >= 0 && p < (int)i) ? M4Mul(world_[p], local) : local;
    }
}

void Character::SetPose(const std::vector<float>& weights, const std::vector<float>& times, float jumpW, float dieW) {
    const int N = (int)nodes_.size();
    std::vector<float> accP(N * 3, 0.f), wP(N, 0.f), accQ(N * 4, 0.f), wQ(N, 0.f);
    float tmp[4];

    for (size_t ci = 0; ci < clips_.size() && ci < weights.size(); ci++) {
        float w = weights[ci];
        if (w <= 1e-4f) continue;
        float tm = (ci < times.size()) ? times[ci] : 0.f;
        for (const Track& tr : clips_[ci].tracks) {
            if (tr.node < 0 || tr.node >= N) continue;
            SampleTrack(tr.times, tr.vals, tr.kind, tm, tmp);
            if (tr.kind == 0) {
                for (int c = 0; c < 3; c++) accP[tr.node * 3 + c] += tmp[c] * w;
                wP[tr.node] += w;
            } else {
                float* a = &accQ[tr.node * 4];
                float d = a[0] * tmp[0] + a[1] * tmp[1] + a[2] * tmp[2] + a[3] * tmp[3];
                float sgn = (wQ[tr.node] > 0 && d < 0) ? -1.f : 1.f;  // mesmo hemisfério antes de somar
                for (int c = 0; c < 4; c++) a[c] += tmp[c] * w * sgn;
                wQ[tr.node] += w;
            }
        }
    }

    // monta a pose local: o que as animações não cobrem (ou cobrem com peso < 1) usa o repouso
    for (int i = 0; i < N; i++) {
        const Node& n = nodes_[i];
        V3 t = n.t;
        if (wP[i] > 0) {
            float rest = std::max(0.f, 1.f - wP[i]);
            t = {accP[i * 3] + n.t.x * rest, accP[i * 3 + 1] + n.t.y * rest, accP[i * 3 + 2] + n.t.z * rest};
        }
        Q4 q = n.r;
        if (wQ[i] > 0) {
            float rest = std::max(0.f, 1.f - wQ[i]);
            float d = accQ[i * 4] * n.r.x + accQ[i * 4 + 1] * n.r.y + accQ[i * 4 + 2] * n.r.z + accQ[i * 4 + 3] * n.r.w;
            float sgn = d < 0 ? -1.f : 1.f;
            q = QNormalize({accQ[i * 4] + n.r.x * rest * sgn, accQ[i * 4 + 1] + n.r.y * rest * sgn,
                            accQ[i * 4 + 2] + n.r.z * rest * sgn, accQ[i * 4 + 3] + n.r.w * rest * sgn});
        }
        localT_[i] = t;
        localQ_[i] = q;
    }
    ComputeWorld();

    // quadril: centraliza no eixo (sem deslocamento de raiz) e tira a subida do pulo,
    // exceto quando morto (dieW). Mesma conta do JS: hips -> espaço do modelo -> volta ao pai.
    if (hips_ >= 0) {
        const M4& hw = world_[hips_];
        V3 T1{hw.m[12], hw.m[13], hw.m[14]};
        float hy = T1.y - jumpW * std::max(0.f, T1.y - 1.78f) * 0.85f;
        V3 T2{T1.x * dieW, hy, T1.z * dieW};
        int p = nodes_[hips_].parent;
        if (p >= 0) {
            localT_[hips_] = M4Point(M4AffineInverse(world_[p]), T2);
            ComputeWorld();
        }
    }

    for (size_t j = 0; j < joints_.size(); j++) jointM_[j] = M4Mul(world_[joints_[j]], ibm_[j]);
}

void Character::Draw(const V3& pos, float yaw, float scaleMul) {
    if (!loaded_) return;
    rlDisableBackfaceCulling();  // o JS usa DoubleSide
    for (auto& sm : meshes_) DrawOne(sm, pos, yaw, scaleMul);
    for (auto& sm : extras_) DrawOne(sm, pos, yaw, scaleMul);
    rlEnableBackfaceCulling();
}

void Character::DrawOne(SkinMesh& sm, const V3& pos, float yaw, float scaleMul) {
    if (!sm.visible) return;
    const float th = yaw + kPi;  // o modelo gira PI no JS (mod.rotation.y = PI)
    const float cs = std::cos(th), sn = std::sin(th);
    const V3 L = {0.35f, 0.8f, 0.45f};
    const float ll = std::sqrt(Dot(L, L));
    const V3 Ln{L.x / ll, L.y / ll, L.z / ll};
    for (int v = 0; v < sm.nv; v++) {
        V3 p0{sm.pos[v * 3], sm.pos[v * 3 + 1], sm.pos[v * 3 + 2]};
        V3 n0{sm.nor[v * 3], sm.nor[v * 3 + 1], sm.nor[v * 3 + 2]};
        V3 ap{0, 0, 0}, an{0, 0, 0};
        for (int k = 0; k < 4; k++) {
            float w = sm.wgt[v * 4 + k];
            if (w <= 0.f) continue;
            int j = sm.jnt[v * 4 + k];
            if (j >= (int)jointM_.size()) continue;
            V3 q = M4Point(jointM_[j], p0), d = M4Dir(jointM_[j], n0);
            ap.x += q.x * w; ap.y += q.y * w; ap.z += q.z * w;
            an.x += d.x * w; an.y += d.y * w; an.z += d.z * w;
        }
        // escala do modelo + rotação em Y + posição no mundo
        const float sc = kScale * scaleMul;
        ap.x *= sc; ap.y *= sc; ap.z *= sc;
        float wx = ap.x * cs + ap.z * sn + pos.x;
        float wz = -ap.x * sn + ap.z * cs + pos.z;
        sm.outP[v * 3] = wx;
        sm.outP[v * 3 + 1] = ap.y + pos.y;
        sm.outP[v * 3 + 2] = wz;
        float al = std::sqrt(Dot(an, an));
        if (al > 1e-8f) { an.x /= al; an.y /= al; an.z /= al; }
        float nx = an.x * cs + an.z * sn, nz = -an.x * sn + an.z * cs;
        sm.outN[v * 3] = nx; sm.outN[v * 3 + 1] = an.y; sm.outN[v * 3 + 2] = nz;
        // iluminação simples por vértice (sem shader): ambiente + difusa
        float lam = std::max(0.f, nx * Ln.x + an.y * Ln.y + nz * Ln.z);
        float sh = std::min(1.f, 0.5f + 0.6f * lam);
        float cr = sm.col[0], cg = sm.col[1], cb = sm.col[2];
        if (!sm.armw.empty()) {  // manga curta: mistura com a pele
            float a = sm.armw[v];
            cr += (skinRgb_[0] - cr) * a; cg += (skinRgb_[1] - cg) * a; cb += (skinRgb_[2] - cb) * a;
        }
        sm.outC[v * 4] = (unsigned char)(std::min(1.f, sh * cr * tint_[0]) * 255.f);
        sm.outC[v * 4 + 1] = (unsigned char)(std::min(1.f, sh * cg * tint_[1]) * 255.f);
        sm.outC[v * 4 + 2] = (unsigned char)(std::min(1.f, sh * cb * tint_[2]) * 255.f);
        sm.outC[v * 4 + 3] = 255;
    }
    UpdateMeshBuffer(sm.mesh, 0, sm.outP.data(), sm.nv * 3 * (int)sizeof(float), 0);
    UpdateMeshBuffer(sm.mesh, 2, sm.outN.data(), sm.nv * 3 * (int)sizeof(float), 0);
    UpdateMeshBuffer(sm.mesh, 3, sm.outC.data(), sm.nv * 4, 0);
    DrawMesh(sm.mesh, sm.mat, MatrixIdentity());
}

// ===================== IK dos braços (porte de rotW / aimB / reach do JS) =====================
namespace {
Q4 QMul(const Q4& a, const Q4& b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
Q4 QInv(const Q4& q) { return {-q.x, -q.y, -q.z, q.w}; }
V3 VSub(const V3& a, const V3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
float VLen(const V3& a) { return std::sqrt(Dot(a, a)); }
V3 VNorm(const V3& a) {
    float l = VLen(a);
    return l > 1e-9f ? V3{a.x / l, a.y / l, a.z / l} : V3{0, 0, 0};
}
// rotação que leva o vetor unitário a até b (THREE.Quaternion.setFromUnitVectors)
Q4 QFromUnit(const V3& a, const V3& b) {
    float r = Dot(a, b) + 1.0f;
    Q4 q;
    if (r < 1e-6f) {
        if (std::fabs(a.x) > std::fabs(a.z)) q = {-a.y, a.x, 0, 0};
        else q = {0, -a.z, a.y, 0};
    } else {
        V3 c = Cross(a, b);
        q = {c.x, c.y, c.z, r};
    }
    return QNormalize(q);
}
// quaternion da parte de rotação de uma matriz afim (colunas normalizadas)
Q4 QFromM4(const M4& a) {
    V3 c0 = VNorm({a.m[0], a.m[1], a.m[2]}), c1 = VNorm({a.m[4], a.m[5], a.m[6]}), c2 = VNorm({a.m[8], a.m[9], a.m[10]});
    float m11 = c0.x, m21 = c0.y, m31 = c0.z, m12 = c1.x, m22 = c1.y, m32 = c1.z, m13 = c2.x, m23 = c2.y, m33 = c2.z;
    float tr = m11 + m22 + m33;
    Q4 q;
    if (tr > 0) {
        float s = 0.5f / std::sqrt(tr + 1.0f);
        q = {(m32 - m23) * s, (m13 - m31) * s, (m21 - m12) * s, 0.25f / s};
    } else if (m11 > m22 && m11 > m33) {
        float s = 2.0f * std::sqrt(1.0f + m11 - m22 - m33);
        q = {0.25f * s, (m12 + m21) / s, (m13 + m31) / s, (m32 - m23) / s};
    } else if (m22 > m33) {
        float s = 2.0f * std::sqrt(1.0f + m22 - m11 - m33);
        q = {(m12 + m21) / s, 0.25f * s, (m23 + m32) / s, (m13 - m31) / s};
    } else {
        float s = 2.0f * std::sqrt(1.0f + m33 - m11 - m22);
        q = {(m13 + m31) / s, (m23 + m32) / s, 0.25f * s, (m21 - m12) / s};
    }
    return QNormalize(q);
}
}  // namespace

// rotW: aplica a rotação de mundo q ao osso (convertida para o espaço do pai)
void Character::RotateBoneWorld(int node, const Q4& q) {
    int p = nodes_[node].parent;
    Q4 qp = (p >= 0) ? QFromM4(world_[p]) : Q4{0, 0, 0, 1};
    Q4 conj = QMul(QMul(QInv(qp), q), qp);
    localQ_[node] = QNormalize(QMul(conj, localQ_[node]));
    ComputeWorld();
}

namespace {
Q4 QAxisAngle(const V3& a, float ang) {
    float s = std::sin(ang * 0.5f);
    return {a.x * s, a.y * s, a.z * s, std::cos(ang * 0.5f)};
}
}  // namespace

void Character::TwistTorso(int sp0, int sp1, int sp2, int head, float tw, float lk, float psi, float yaw) {
    if (!loaded_) return;
    // eixos do mundo do jogo -> espaço do modelo (mesma conta de ReachWorld: o modelo gira yaw + PI)
    const float th = yaw + kPi, cs = std::cos(th), sn = std::sin(th);
    auto toModel = [&](const V3& a) { return V3{a.x * cs - a.z * sn, a.y, a.x * sn + a.z * cs}; };
    const V3 Y = toModel({0, 1, 0}), AX = toModel({std::cos(psi), 0, -std::sin(psi)});  // AX = "direita" do tronco
    const int bs[3] = {sp0, sp1, sp2};
    const float ws[3] = {0.28f, 0.32f, 0.3f};
    for (int i = 0; i < 3; i++) {
        if (bs[i] < 0) continue;
        Q4 q1 = QAxisAngle(Y, tw * ws[i]);
        RotateBoneWorld(bs[i], QMul(QAxisAngle(AX, lk * 0.5f * ws[i] * 1.2f), q1));
    }
    if (head >= 0) RotateBoneWorld(head, QMul(QAxisAngle(AX, lk * 0.35f), QAxisAngle(Y, tw * 0.1f)));
}

void Character::ReactBend(int sp0, int sp1, int sp2, int head, float pitch, float roll, float twist, float hp, float hr, float psi, float yaw) {
    if (!loaded_) return;
    const float th = yaw + kPi, cs = std::cos(th), sn = std::sin(th);
    auto toModel = [&](const V3& a) { return V3{a.x * cs - a.z * sn, a.y, a.x * sn + a.z * cs}; };
    const V3 Y = toModel({0, 1, 0}), AX = toModel({std::cos(psi), 0, -std::sin(psi)}), FW = toModel({-std::sin(psi), 0, -std::cos(psi)});
    const int bs[3] = {sp0, sp1, sp2};
    const float ws[3] = {0.30f, 0.35f, 0.35f};
    for (int i = 0; i < 3; i++) {
        if (bs[i] < 0) continue;
        // frente = girar para -AX (rotação positiva em AX inclina para trás, como em TwistTorso); direita = girar em FW
        Q4 q = QMul(QAxisAngle(FW, roll * ws[i]), QAxisAngle(AX, -pitch * ws[i]));
        RotateBoneWorld(bs[i], QMul(QAxisAngle(Y, twist * ws[i]), q));
    }
    if (head >= 0) RotateBoneWorld(head, QMul(QAxisAngle(FW, hr), QAxisAngle(AX, -hp)));
}

// aimB: gira `bone` para que o vetor osso->filho aponte para `to`
void Character::AimBone(int bone, int child, const V3& to, float frac) {
    V3 p0 = NodeModelPos(bone), p1 = NodeModelPos(child);
    V3 v1 = VNorm(VSub(p1, p0)), v2 = VNorm(VSub(to, p0));
    if (VLen(v1) < 1e-9f || VLen(v2) < 1e-9f) return;
    Q4 q = QFromUnit(v1, v2);
    if (frac < 1.0f) q = QSlerp(Q4{0, 0, 0, 1}, q, frac);
    RotateBoneWorld(bone, q);
}

void Character::ReachWorld(int up, int fo, int ha, const V3& targetW, const V3& poleW, const V3& pos, float yaw, float scaleMul) {
    if (!loaded_ || up < 0 || fo < 0 || ha < 0) return;
    // mundo do jogo -> espaço do modelo (inverso de NodeWorldPos)
    const float sc = kScale * scaleMul, th = yaw + kPi, cs = std::cos(th), sn = std::sin(th);
    V3 d{targetW.x - pos.x, targetW.y - pos.y, targetW.z - pos.z};
    V3 T{(d.x * cs - d.z * sn) / sc, d.y / sc, (d.x * sn + d.z * cs) / sc};
    V3 pole{poleW.x * cs - poleW.z * sn, poleW.y, poleW.x * sn + poleW.z * cs};

    V3 pS = NodeModelPos(up), pE = NodeModelPos(fo), pH = NodeModelPos(ha);
    float l1 = VLen(VSub(pE, pS)), l2 = VLen(VSub(pH, pE));
    V3 dd = VSub(T, pS);
    // os limites do JS (.02 e .995) estão em metros; aqui o espaço do modelo é 1/sc maior
    float dist = std::min(std::max(VLen(dd), std::fabs(l1 - l2) + 0.02f / sc), (l1 + l2) * 0.995f);
    dd = VNorm(dd);
    float a = (l1 * l1 - l2 * l2 + dist * dist) / (2 * dist), hh = std::sqrt(std::max(0.f, l1 * l1 - a * a));
    float pd = Dot(pole, dd);
    V3 pv{pole.x - dd.x * pd, pole.y - dd.y * pd, pole.z - dd.z * pd};
    if (Dot(pv, pv) < 1e-6f) pv = {0, -1, 0};
    pv = VNorm(pv);
    V3 el{pS.x + dd.x * a + pv.x * hh, pS.y + dd.y * a + pv.y * hh, pS.z + dd.z * a + pv.z * hh};
    V3 tg{pS.x + dd.x * dist, pS.y + dd.y * dist, pS.z + dd.z * dist};
    AimBone(up, fo, el, 1.0f);
    AimBone(fo, ha, tg, 1.0f);
}

void Character::AimSegment(int bone, int child, const V3& d, float frac, float yaw) {
    if (!loaded_ || bone < 0 || child < 0 || frac <= 1e-4f) return;
    const float th = yaw + kPi, cs = std::cos(th), sn = std::sin(th);
    V3 dm{d.x * cs - d.z * sn, d.y, d.x * sn + d.z * cs};
    V3 p0 = NodeModelPos(bone);
    AimBone(bone, child, V3{p0.x + dm.x, p0.y + dm.y, p0.z + dm.z}, std::min(1.f, frac));
}

void Character::SetHipsWorld(const V3& tw, const V3& pos, float yaw, float frac) {
    if (!loaded_ || hips_ < 0 || frac <= 1e-4f) return;
    const float sc = kScale, th = yaw + kPi, cs = std::cos(th), sn = std::sin(th);
    V3 d{tw.x - pos.x, tw.y - pos.y, tw.z - pos.z};
    V3 T{(d.x * cs - d.z * sn) / sc, d.y / sc, (d.x * sn + d.z * cs) / sc};
    V3 cur = NodeModelPos(hips_);
    float f = std::min(1.f, frac);
    V3 n{cur.x + (T.x - cur.x) * f, cur.y + (T.y - cur.y) * f, cur.z + (T.z - cur.z) * f};
    int p = nodes_[hips_].parent;
    if (p < 0) return;
    localT_[hips_] = M4Point(M4AffineInverse(world_[p]), n);
    ComputeWorld();
}

void Character::RefreshSkin() {
    for (size_t j = 0; j < joints_.size(); j++) jointM_[j] = M4Mul(world_[joints_[j]], ibm_[j]);
}

// ===================== roupas personalizadas =====================
namespace {
bool ParseHex(const std::string& h, float* o) {
    if (h.size() != 7 || h[0] != '#') return false;
    for (int i = 0; i < 3; i++) o[i] = (float)std::strtol(h.substr(1 + i * 2, 2).c_str(), nullptr, 16) / 255.f;
    return true;
}
std::string Lower(std::string s) {
    for (auto& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}
bool Has(const std::string& s, const char* sub) { return Lower(s).find(sub) != std::string::npos; }
float JNum(const JVal* v, size_t i, float d = 0) { return (v && v->type == JVal::Arr && i < v->arr.size()) ? (float)v->arr[i].num : d; }
}  // namespace

bool OutfitDB::Load(const std::string& path) {
    loaded = false;
    items.clear(); models.clear(); texes.clear(); presets.clear(); blob.clear();
    for (auto& b : bySlot) b.clear();
    auto raw = ReadAllBytes(path);
    if (raw.size() < 8) { TraceLog(LOG_WARNING, "Roupas: %s nao encontrado (segue o corpo padrao)", path.c_str()); return false; }
    uint32_t jl = ReadAt<uint32_t>(raw, 0);
    if (4 + (size_t)jl > raw.size()) return false;
    JVal root;
    if (!JsonParser::Parse(std::string((const char*)raw.data() + 4, jl), root)) { TraceLog(LOG_ERROR, "Roupas: JSON invalido"); return false; }
    blob.assign(raw.begin() + 4 + jl, raw.end());

    if (const JVal* it = root.Get("items"))
        for (const JVal& v : it->arr) {
            OutfitItem o;
            o.slot = v.Str_("s"); o.id = v.Str_("id"); o.model = v.Str_("m"); o.k = v.Str_("k"); o.c = v.Str_("c"); o.t = v.Str_("t");
            items.push_back(o);
        }
    for (int i = 0; i < (int)items.size(); i++)
        for (int s = 0; s < OutfitCfg::kSlots; s++)
            if (items[i].slot == OutfitCfg::kSlotName[s]) bySlot[s].push_back(i);
    if (const JVal* ms = root.Get("models"))
        for (const auto& kv : ms->obj) {
            const JVal& v = kv.second;
            OutfitModel m;
            m.nv = (int)v.Num_("nv"); m.ni = (int)v.Num_("ni");
            for (int k = 0; k < 3; k++) { m.lo[k] = JNum(v.Get("lo"), k); m.sc[k] = JNum(v.Get("sc"), k, 1); }
            for (int k = 0; k < 2; k++) { m.ulo[k] = JNum(v.Get("ulo"), k); m.usc[k] = JNum(v.Get("usc"), k, 1); }
            if (const JVal* g = v.Get("groups"))
                for (const JVal& gv : g->arr) m.groups.push_back({(int)gv.Num_("mat"), (int)gv.Num_("n"), (int)gv.Num_("off")});
            m.p = (long)v.Num_("p"); m.n = (long)v.Num_("n"); m.u = (long)v.Num_("u"); m.j = (long)v.Num_("j");
            m.w = (long)v.Num_("w"); m.i = (long)v.Num_("i"); m.a = (long)v.Num_("a", -1);
            if (const JVal* mt = v.Get("mats"))
                if (mt->type == JVal::Arr) for (const JVal& sv : mt->arr) m.mats.push_back(sv.str);
            models[kv.first] = m;
        }
    if (const JVal* ts = root.Get("texes"))
        for (const auto& kv : ts->obj) {
            OutfitTex t;
            t.alpha = kv.second.Num_("a") > 0.5; t.off = (size_t)kv.second.Num_("o"); t.len = (size_t)kv.second.Num_("n");
            texes[kv.first] = t;
        }
    if (const JVal* ps = root.Get("presets"))
        for (const JVal& v : ps->arr) {
            OutfitPreset p;
            p.name = v.Str_("n"); p.desc = v.Str_("d");
            if (const JVal* o = v.Get("o")) {
                if (const JVal* st = o->Get("st"))
                    for (int s = 0; s < OutfitCfg::kSlots; s++) p.o.st[s] = st->Str_(OutfitCfg::kSlotName[s]);
                if (const JVal* tn = o->Get("tn"))
                    for (int s = 0; s < OutfitCfg::kSlots; s++) p.o.tn[s] = tn->Str_(OutfitCfg::kSlotName[s]);
                p.o.sk = (int)o->Num_("sk", 1); p.o.hc = (int)o->Num_("hc", 0);
            }
            presets.push_back(p);
        }
    loaded = !items.empty() && !models.empty();
    TraceLog(LOG_INFO, "Roupas: %d itens, %d modelos, %d texturas, %d presets", (int)items.size(), (int)models.size(), (int)texes.size(), (int)presets.size());
    return loaded;
}

const OutfitItem* OutfitDB::Find(int slot, const std::string& id) const {
    if (slot < 0 || slot >= OutfitCfg::kSlots || id.empty()) return nullptr;
    std::string l = Lower(id);
    for (int i : bySlot[slot])
        if (Lower(items[i].id) == l) return &items[i];
    return nullptr;
}

OutfitState OutfitDB::Random() const {
    OutfitState r;
    r.hc = GetRandomValue(0, 6);
    auto pick = [&](int s) { return bySlot[s].empty() ? std::string() : items[bySlot[s][GetRandomValue(0, (int)bySlot[s].size() - 1)]].id; };
    r.st[5] = pick(5); r.st[6] = pick(6); r.st[7] = pick(7);
    if (GetRandomValue(0, 99) < 70) r.st[0] = pick(0);
    if (GetRandomValue(0, 99) < 45) r.st[2] = pick(2);
    if (GetRandomValue(0, 99) < 50) r.st[4] = pick(4);
    if (GetRandomValue(0, 99) < 30) r.st[3] = pick(3);
    if (GetRandomValue(0, 99) < 20) r.st[1] = pick(1);
    if (GetRandomValue(0, 99) < 40) r.st[8] = pick(8);
    return r;
}

bool SaveOutfitState(const std::string& path, const OutfitState& s) {
    FILE* f = std::fopen(path.c_str(), "w");
    if (!f) return false;
    for (int i = 0; i < OutfitCfg::kSlots; i++) {
        if (!s.st[i].empty()) std::fprintf(f, "st.%s=%s\n", OutfitCfg::kSlotName[i], s.st[i].c_str());
        if (!s.tn[i].empty()) std::fprintf(f, "tn.%s=%s\n", OutfitCfg::kSlotName[i], s.tn[i].c_str());
    }
    std::fprintf(f, "sk=%d\nhc=%d\n", s.sk, s.hc);
    std::fclose(f);
    return true;
}

OutfitState LoadOutfitState(const std::string& path, const OutfitDB& db) {
    OutfitState r;
    FILE* f = std::fopen(path.c_str(), "r");
    if (!f) return r;
    char line[256];
    while (std::fgets(line, sizeof line, f)) {
        std::string l = line;
        while (!l.empty() && (l.back() == '\n' || l.back() == '\r')) l.pop_back();
        size_t eq = l.find('=');
        if (eq == std::string::npos) continue;
        std::string k = l.substr(0, eq), v = l.substr(eq + 1);
        if (k == "sk") { int x = std::atoi(v.c_str()); if (x >= 0 && x < 5) r.sk = x; }
        else if (k == "hc") { int x = std::atoi(v.c_str()); if (x >= 0 && x < 7) r.hc = x; }
        else if (k.rfind("st.", 0) == 0 || k.rfind("tn.", 0) == 0) {
            for (int s = 0; s < OutfitCfg::kSlots; s++) {
                if (k.substr(3) != OutfitCfg::kSlotName[s]) continue;
                if (k[0] == 's') { const OutfitItem* it = db.Find(s, v); if (it) r.st[s] = it->id; }
                else if (v.size() == 7 && v[0] == '#') r.tn[s] = Lower(v);
            }
        }
    }
    std::fclose(f);
    return r;
}

bool Character::LoadOutfits(const std::string& packPath) { return db_.Load(packPath); }

Character::SkinMesh Character::MakeMesh(const std::vector<float>& pos, const std::vector<float>& nor, const std::vector<float>& uv,
                                        const std::vector<uint8_t>& jnt, const std::vector<float>& wgt, const std::vector<uint16_t>& idx) {
    SkinMesh sm;
    const int nv = (int)(pos.size() / 3), ni = (int)idx.size();
    sm.nv = nv; sm.ni = ni;
    sm.pos = pos; sm.nor = nor; sm.jnt = jnt; sm.wgt = wgt;
    Mesh m{};
    m.vertexCount = nv;
    m.triangleCount = ni / 3;
    m.vertices = (float*)MemAlloc(nv * 3 * sizeof(float));
    m.normals = (float*)MemAlloc(nv * 3 * sizeof(float));
    m.texcoords = (float*)MemAlloc(nv * 2 * sizeof(float));
    m.colors = (unsigned char*)MemAlloc(nv * 4);
    m.indices = (unsigned short*)MemAlloc(ni * sizeof(unsigned short));
    std::memcpy(m.vertices, pos.data(), nv * 3 * sizeof(float));
    std::memcpy(m.normals, nor.data(), nv * 3 * sizeof(float));
    std::memcpy(m.texcoords, uv.data(), nv * 2 * sizeof(float));
    std::memset(m.colors, 255, nv * 4);
    std::memcpy(m.indices, idx.data(), ni * sizeof(unsigned short));
    UploadMesh(&m, true);
    sm.mesh = m;
    sm.mat = LoadMaterialDefault();
    sm.outP.resize(nv * 3); sm.outN.resize(nv * 3); sm.outC.resize(nv * 4);
    return sm;
}

// splitBody do JS: separa a malha 0 em torso / braços / mãos pela distância ao eixo (x * 0.0461).
void Character::SplitBody() {
    if (meshes_.empty()) return;
    SkinMesh orig = meshes_[0];
    const Mesh& m = orig.mesh;
    std::vector<uint16_t> T[3];
    const float KR = 0.04612548276782036f;
    for (int t = 0; t + 2 < orig.ni; t += 3) {
        uint16_t a = m.indices[t], b = m.indices[t + 1], c = m.indices[t + 2];
        float cx = std::fabs((orig.pos[a * 3] + orig.pos[b * 3] + orig.pos[c * 3]) / 3.f * KR);
        int k = cx < 0.4f ? 0 : (cx < 1.28f ? 1 : 2);
        T[k].push_back(a); T[k].push_back(b); T[k].push_back(c);
    }
    std::vector<float> uv(m.texcoords, m.texcoords + orig.nv * 2);
    Texture2D tex = orig.mat.maps[MATERIAL_MAP_DIFFUSE].texture;
    SkinMesh parts[3];
    for (int k = 0; k < 3; k++) {
        if (T[k].empty()) T[k] = {0, 0, 0};  // malha vazia: um triângulo degenerado
        parts[k] = MakeMesh(orig.pos, orig.nor, uv, orig.jnt, orig.wgt, T[k]);
        parts[k].mat.maps[MATERIAL_MAP_DIFFUSE].texture = tex;
        parts[k].body = k;
    }
    parts[0].tex = orig.tex;  // só a primeira é dona da textura
    UnloadMesh(orig.mesh);
    orig.mat.maps[MATERIAL_MAP_DIFFUSE].texture.id = 0;
    UnloadMaterial(orig.mat);
    meshes_[0] = parts[0];
    meshes_.push_back(parts[1]);
    meshes_.push_back(parts[2]);
}

void Character::ClearExtras() {
    for (auto& sm : extras_) {
        UnloadMesh(sm.mesh);
        sm.mat.maps[MATERIAL_MAP_DIFFUSE].texture.id = 0;
        MemFree(sm.mat.maps);  // não usa UnloadMaterial: o shader (alphaShader_) é compartilhado
        sm.mat.maps = nullptr;
    }
    extras_.clear();
}

void Character::ApplyTone(int tone) {
    if (tone < 0 || tone > 4) tone = 1;
    tone_ = tone;
    ParseHex(OutfitCfg::kTones[tone], skinRgb_);
    float a[3], b[3];
    ParseHex(OutfitCfg::kTones[tone], a);
    ParseHex(OutfitCfg::kTones[1], b);
    float f[3];
    for (int k = 0; k < 3; k++) f[k] = std::min(2.2f, a[k] / std::max(b[k], 0.02f));
    auto retint = [&](const Image& base, int bodyId) {
        if (!base.data) return;
        Texture2D t{};
        for (auto& sm : meshes_) if (sm.body == bodyId) t = sm.mat.maps[MATERIAL_MAP_DIFFUSE].texture;
        if (t.id == 0) return;
        const size_t n = (size_t)base.width * base.height;
        std::vector<unsigned char> px(n * 4);
        const unsigned char* src = (const unsigned char*)base.data;
        for (size_t i = 0; i < n; i++) {
            px[i * 4] = (unsigned char)std::min(255.f, src[i * 4] * f[0]);
            px[i * 4 + 1] = (unsigned char)std::min(255.f, src[i * 4 + 1] * f[1]);
            px[i * 4 + 2] = (unsigned char)std::min(255.f, src[i * 4 + 2] * f[2]);
            px[i * 4 + 3] = src[i * 4 + 3];
        }
        UpdateTexture(t, px.data());
    };
    retint(bodyBase_, 0);
    retint(headBase_, 3);
}

Texture2D Character::GetTex(const std::string& key, bool comp, const std::string& skinHex, const std::string& hairHex) {
    std::string ck = key + "|" + (comp ? skinHex : "") + "|" + hairHex;
    auto it = texCache_.find(ck);
    if (it != texCache_.end()) return it->second;
    auto tf = db_.texes.find(key);
    if (tf == db_.texes.end() || tf->second.off + tf->second.len > db_.blob.size()) return whiteTex_;
    Image im = LoadImageFromMemory(".png", db_.blob.data() + tf->second.off, (int)tf->second.len);
    if (!im.data) return whiteTex_;
    ImageFormat(&im, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    unsigned char* d = (unsigned char*)im.data;
    const int w = im.width, h = im.height;
    if (comp) {  // textura com transparência sobre a cor da pele
        float sk[3] = {0.5f, 0.4f, 0.3f};
        ParseHex(skinHex, sk);
        for (int i = 0; i < w * h; i++) {
            float a = d[i * 4 + 3] / 255.f;
            for (int c = 0; c < 3; c++) d[i * 4 + c] = (unsigned char)(sk[c] * 255.f * (1 - a) + d[i * 4 + c] * a);
            d[i * 4 + 3] = 255;
        }
    } else if (!hairHex.empty()) {  // hairRecolor do JS: recolore só os fios escuros, o rosto fica como está
        float c[3] = {0, 0, 0};
        ParseHex(hairHex, c);
        for (int py = 0; py < h; py++)
            for (int px = 0; px < w; px++) {
                if (px > w * 0.58f && py > h * 0.3f) continue;
                unsigned char* q = d + (py * w + px) * 4;
                float l = q[0] * 0.3f + q[1] * 0.59f + q[2] * 0.11f;
                if (l > 70) continue;
                float f = std::max(0.45f, std::min(2.2f, l / 26.f));
                for (int k = 0; k < 3; k++) q[k] = (unsigned char)std::min(255.f, c[k] * 255.f * f);
            }
    }
    Texture2D t = LoadTextureFromImage(im);
    UnloadImage(im);
    SetTextureWrap(t, TEXTURE_WRAP_REPEAT);
    SetTextureFilter(t, TEXTURE_FILTER_BILINEAR);
    texCache_[ck] = t;
    return t;
}

void Character::Dress(const OutfitState& o) {
    if (!loaded_) return;
    ClearExtras();
    for (auto& sm : meshes_) sm.visible = true;
    ApplyTone(o.sk);
    if (!db_.loaded || !o.Any()) return;
    const std::string skinHex = OutfitCfg::kTones[o.sk >= 0 && o.sk < 5 ? o.sk : 1];
    const std::string hairHex = OutfitCfg::kHair[o.hc >= 0 && o.hc < 7 ? o.hc : 0];

    const bool hasTorso = !o.st[5].empty(), hasLegs = !o.st[6].empty(), hasShoes = !o.st[7].empty();
    for (auto& sm : meshes_) {
        if (sm.body == 0 || sm.body == 1) sm.visible = !hasTorso;
        else if (sm.body == 5) sm.visible = !hasLegs;
        else if (sm.body == 4) sm.visible = !hasShoes;
    }

    struct Spec { std::string tex, color, hair; };
    auto addModel = [&](const std::string& modelName, int slot, const std::vector<Spec>& specs, bool cut, bool arm) {
        auto mi = db_.models.find(modelName);
        if (mi == db_.models.end()) return;
        const OutfitModel& m = mi->second;
        const int nv = m.nv;
        if (nv <= 0 || m.p + (long)nv * 6 > (long)db_.blob.size() || m.i + (long)m.ni * 2 > (long)db_.blob.size()) return;
        const uint8_t* B = db_.blob.data();
        std::vector<float> pos(nv * 3), nor(nv * 3), uv(nv * 2), wgt(nv * 4), armw;
        std::vector<uint8_t> jnt(nv * 4);
        for (int v = 0; v < nv; v++) {
            for (int k = 0; k < 3; k++) {
                uint16_t p16; std::memcpy(&p16, B + m.p + (v * 3 + k) * 2, 2);
                pos[v * 3 + k] = m.lo[k] + p16 / 65535.f * m.sc[k];
                nor[v * 3 + k] = (int8_t)B[m.n + v * 3 + k] / 127.f;
            }
            for (int k = 0; k < 2; k++) {
                uint16_t u16; std::memcpy(&u16, B + m.u + (v * 2 + k) * 2, 2);
                uv[v * 2 + k] = m.ulo[k] + u16 / 65535.f * m.usc[k];
            }
            for (int k = 0; k < 4; k++) { jnt[v * 4 + k] = B[m.j + v * 4 + k]; wgt[v * 4 + k] = B[m.w + v * 4 + k] / 255.f; }
        }
        if (arm && m.a >= 0 && m.a + nv <= (long)db_.blob.size()) {
            armw.resize(nv);
            for (int v = 0; v < nv; v++) armw[v] = B[m.a + v] / 255.f;
        }
        std::vector<uint16_t> idxAll(m.ni);
        std::memcpy(idxAll.data(), B + m.i, (size_t)m.ni * 2);
        std::vector<OutfitModel::G> groups = m.groups;
        if (groups.empty()) groups.push_back({0, m.ni, 0});
        for (const auto& g : groups) {
            std::vector<uint16_t> tris;
            for (int t = g.off; t + 2 < g.off + g.n && t + 2 < m.ni; t += 3) {
                uint16_t a = idxAll[t], b = idxAll[t + 1], c = idxAll[t + 2];
                if (a >= nv || b >= nv || c >= nv) continue;
                float cx = (pos[a * 3] + pos[b * 3] + pos[c * 3]) / 3.f, cy = (pos[a * 3 + 1] + pos[b * 3 + 1] + pos[c * 3 + 1]) / 3.f,
                      cz = (pos[a * 3 + 2] + pos[b * 3 + 2] + pos[c * 3 + 2]) / 3.f;
                if (slot == 0 && (cz > 2.8f && cy < 67.6f && std::fabs(cx) < 3.7f)) continue;  // franja não cobre o rosto
                if (slot == 5 && cy > 65.9f) continue;                                         // gola/capuz não cobrem a cabeça
                tris.push_back(a); tris.push_back(b); tris.push_back(c);
            }
            if (tris.empty()) continue;
            Spec sp = (g.mat >= 0 && g.mat < (int)specs.size()) ? specs[g.mat] : (specs.empty() ? Spec{} : specs[0]);
            // só os vértices usados por este grupo (o skinning roda por vértice a cada quadro)
            std::vector<int> remap(nv, -1);
            int nu = 0;
            for (uint16_t t : tris) if (remap[t] < 0) remap[t] = nu++;
            std::vector<float> gp(nu * 3), gn(nu * 3), gu(nu * 2), gw(nu * 4), garm;
            std::vector<uint8_t> gj(nu * 4);
            if (!armw.empty()) garm.resize(nu);
            for (int v = 0; v < nv; v++) {
                int r = remap[v];
                if (r < 0) continue;
                for (int k = 0; k < 3; k++) { gp[r * 3 + k] = pos[v * 3 + k]; gn[r * 3 + k] = nor[v * 3 + k]; }
                for (int k = 0; k < 2; k++) gu[r * 2 + k] = uv[v * 2 + k];
                for (int k = 0; k < 4; k++) { gj[r * 4 + k] = jnt[v * 4 + k]; gw[r * 4 + k] = wgt[v * 4 + k]; }
                if (!armw.empty()) garm[r] = armw[v];
            }
            for (uint16_t& t : tris) t = (uint16_t)remap[t];
            SkinMesh sm = MakeMesh(gp, gn, gu, gj, gw, tris);
            if (!sp.tex.empty()) {
                const OutfitTex& ot = db_.texes[sp.tex];
                bool comp = !cut && ot.alpha;
                Texture2D tx = GetTex(sp.tex, comp, skinHex, sp.hair);
                sm.mat.maps[MATERIAL_MAP_DIFFUSE].texture = tx;
                sm.alphaTest = cut;
                if (cut && haveAlphaShader_) sm.mat.shader = alphaShader_;
            } else {
                sm.mat.maps[MATERIAL_MAP_DIFFUSE].texture = whiteTex_;
                float c[3] = {0.43f, 0.44f, 0.46f};
                ParseHex(sp.color, c);
                sm.col[0] = c[0]; sm.col[1] = c[1]; sm.col[2] = c[2];
                sm.armw = garm;
            }
            extras_.push_back(std::move(sm));
        }
    };

    // pés de chinelo: pele lisa
    if (hasShoes) {
        const OutfitItem* sh = db_.Find(7, o.st[7]);
        if (sh && sh->model == "flipflop") addModel("feet", 7, {{"", skinHex, ""}, {"", skinHex, ""}, {"", skinHex, ""}, {"", skinHex, ""}}, true, false);
    }
    static const char* kArmSkin[] = {"tshirt", "tshirt2", "hawaii", "shirta", "baskball", "sleevt", "vest"};
    for (int s = 0; s < OutfitCfg::kSlots; s++) {
        if (o.st[s].empty()) continue;
        const OutfitItem* it = db_.Find(s, o.st[s]);
        if (!it) continue;
        auto mi = db_.models.find(it->model);
        if (mi == db_.models.end()) continue;
        const OutfitModel& m = mi->second;
        std::string tint = !o.tn[s].empty() ? o.tn[s] : it->c;
        std::string tex = (tint.empty() && !it->t.empty() && db_.texes.count(it->t)) ? it->t : "";
        std::string flat = !tint.empty() ? tint : (it->k.empty() ? std::string("#6e7076") : it->k);
        int ng = 1;
        for (const auto& g : m.groups) ng = std::max(ng, g.mat + 1);
        std::vector<Spec> specs(ng);
        for (int gi = 0; gi < ng; gi++) {
            if (s == 0) {  // cabelo
                std::string tk = (gi < (int)m.mats.size() && !m.mats[gi].empty()) ? m.mats[gi] : it->t;
                bool blond = Has(it->id, "blond");
                if (!tk.empty() && db_.texes.count(tk)) {
                    std::string hc = blond ? "" : hairHex;
                    if (hc == "#17120f") hc = "";
                    specs[gi] = {tk, "", hc};
                } else specs[gi] = {"", blond ? "#c9a65a" : hairHex, ""};
            } else specs[gi] = tex.empty() ? Spec{"", flat, ""} : Spec{tex, "", ""};
        }
        bool comp = (s == 5 || s == 6 || s == 7) && !tex.empty();
        bool arm = false;
        if (s == 5 && (!tint.empty() || it->t.empty()) && m.a >= 0)
            for (const char* a : kArmSkin) if (it->model == a) arm = true;
        addModel(it->model, s, specs, !comp, arm);
    }
}
