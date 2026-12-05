#include "character.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "fileio.hpp"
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

bool Character::Load(const std::string& dir) {
    Unload();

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
    for (const auto& l : ReadLines(dir + "/player.txt")) {
        if (l.rfind("nmeshes ", 0) == 0) nmeshes = std::atoi(l.c_str() + 8);
    }
    meshes_.resize(nmeshes);
    for (int i = 0; i < nmeshes; i++) {
        auto b = ReadAllBytes(dir + "/mesh" + std::to_string(i) + ".bin");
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
        sm.tex = LoadTexture((dir + "/tex" + std::to_string(texIdx) + ".png").c_str());
        if (sm.tex.id > 0) {
            SetTextureWrap(sm.tex, TEXTURE_WRAP_REPEAT);
            SetTextureFilter(sm.tex, TEXTURE_FILTER_BILINEAR);
            sm.mat.maps[MATERIAL_MAP_DIFFUSE].texture = sm.tex;
        }
        sm.outP.resize(nv * 3);
        sm.outN.resize(nv * 3);
        sm.outC.resize(nv * 4);
    }

    loaded_ = true;
    TraceLog(LOG_INFO, "Character: %d ossos, %d juntas, %d clips, %d malhas", nn, nj, (int)clips_.size(), nmeshes);
    return true;
}

void Character::Unload() {
    if (loaded_) {
        for (auto& sm : meshes_) {
            UnloadMesh(sm.mesh);
            sm.mat.maps[MATERIAL_MAP_DIFFUSE].texture.id = 0;  // a textura é descarregada abaixo, uma vez só
            UnloadMaterial(sm.mat);
            UnloadTexture(sm.tex);
        }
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
    const float th = yaw + kPi;  // o modelo gira PI no JS (mod.rotation.y = PI)
    const float cs = std::cos(th), sn = std::sin(th);
    const V3 L = {0.35f, 0.8f, 0.45f};
    const float ll = std::sqrt(Dot(L, L));
    const V3 Ln{L.x / ll, L.y / ll, L.z / ll};

    rlDisableBackfaceCulling();  // o JS usa DoubleSide
    for (auto& sm : meshes_) {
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
            float sh = std::min(1.f, 0.5f + 0.6f * lam) * (221.f / 255.f);  // 0xdddddd do JS
            sm.outC[v * 4] = (unsigned char)(sh * tint_[0] * 255.f);
            sm.outC[v * 4 + 1] = (unsigned char)(sh * tint_[1] * 255.f);
            sm.outC[v * 4 + 2] = (unsigned char)(sh * tint_[2] * 255.f);
            sm.outC[v * 4 + 3] = 255;
        }
        UpdateMeshBuffer(sm.mesh, 0, sm.outP.data(), sm.nv * 3 * (int)sizeof(float), 0);
        UpdateMeshBuffer(sm.mesh, 2, sm.outN.data(), sm.nv * 3 * (int)sizeof(float), 0);
        UpdateMeshBuffer(sm.mesh, 3, sm.outC.data(), sm.nv * 4, 0);
        DrawMesh(sm.mesh, sm.mat, MatrixIdentity());
    }
    rlEnableBackfaceCulling();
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

void Character::RefreshSkin() {
    for (size_t j = 0; j < joints_.size(); j++) jointM_[j] = M4Mul(world_[joints_[j]], ibm_[j]);
}
