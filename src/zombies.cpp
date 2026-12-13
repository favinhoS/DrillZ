#include "zombies.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "fileio.hpp"
#include "minijson.hpp"
#include "raymath.h"
#include "rlgl.h"

namespace {
constexpr float kTS = 0.0115f;  // ZV.TS do JS: escala dos modelos Source
constexpr float kFps = 30.0f;

std::string ZKey(std::string n) {
    std::string low;
    for (char c : n) low += (char)std::tolower((unsigned char)c);
    const std::string pre = "valvebiped.";
    if (low.compare(0, pre.size(), pre) == 0) low = low.substr(pre.size());
    std::string o;
    for (char c : low)
        if (std::isalnum((unsigned char)c)) o += c;
    if (o.size() >= 5 && o.compare(o.size() - 5, 5, "toe0") == 0) o.erase(o.size() - 1);  // toe0 -> toe
    return o;
}

bool EndsWith(const std::string& s, const char* suf) {
    size_t n = std::strlen(suf);
    return s.size() >= n && s.compare(s.size() - n, n, suf) == 0;
}

// quaternion a partir de Euler 'ZYX' (igual ao THREE.Euler)
Q4 QFromEulerZYX(float x, float y, float z) {
    float c1 = std::cos(x / 2), c2 = std::cos(y / 2), c3 = std::cos(z / 2);
    float s1 = std::sin(x / 2), s2 = std::sin(y / 2), s3 = std::sin(z / 2);
    return {s1 * c2 * c3 - c1 * s2 * s3, c1 * s2 * c3 + s1 * c2 * s3, c1 * c2 * s3 - s1 * s2 * c3, c1 * c2 * c3 + s1 * s2 * s3};
}

M4 M4Scale3(float sx, float sy, float sz) { return M4FromTRS({0, 0, 0}, {0, 0, 0, 1}, {sx, sy, sz}); }

unsigned char Ch(unsigned v, int sh) { return (unsigned char)((v >> sh) & 255); }

const char* kAllClips[] = {
    "Burster_AttackBurst", "MeleeHeavy_AttackBite", "MeleeHeavy_AttackLeftA", "MeleeHeavy_AttackRightA", "MeleeHeavy_AttackTwoHand",
    "MeleeHeavy_Bored", "MeleeHeavy_HitFront", "MeleeHeavy_HitHead", "MeleeHeavy_StandIdle", "MeleeHeavy_WalkF",
    "Screamer_AttackScreamerIn", "Screamer_AttackScreamerLoop", "Scuttler_AttackTwoHand", "Scuttler_DeathB", "Scuttler_DeathF",
    "Scuttler_HitFront", "Scuttler_HitHead", "Scuttler_RunF", "Scuttler_StandIdle", "Scuttler_WalkF", "Vomiter_AttackVomit",
    "ZombieStandard_AttackBite", "ZombieStandard_AttackLeftA", "ZombieStandard_AttackLeftB", "ZombieStandard_AttackLeftC",
    "ZombieStandard_AttackRightA", "ZombieStandard_AttackRightB", "ZombieStandard_AttackRightC", "ZombieStandard_AttackTwoHand",
    "ZombieStandard_Bored", "ZombieStandard_CrawlAttackBite", "ZombieStandard_CrawlAttackRight", "ZombieStandard_CrawlDeathB",
    "ZombieStandard_CrawlDeathF", "ZombieStandard_CrawlF", "ZombieStandard_CrawlHitFront", "ZombieStandard_CrawlHitHead",
    "ZombieStandard_CrawlIdle", "ZombieStandard_DeathB", "ZombieStandard_DeathF", "ZombieStandard_DeathL", "ZombieStandard_DeathR",
    "ZombieStandard_Eating", "ZombieStandard_HitFront", "ZombieStandard_HitHead", "ZombieStandard_Jump", "ZombieStandard_RisingUp",
    "ZombieStandard_RunF", "ZombieStandard_StandIdle", "ZombieStandard_WalkF"};

// estado -> animações de ataque de cada tipo (ZAT do JS)
const std::vector<std::string>& AttackSet(char t) {
    static const std::vector<std::string> w = {"AttackLeftA", "AttackLeftB", "AttackLeftC", "AttackRightA", "AttackRightB", "AttackRightC", "AttackTwoHand", "AttackBite"};
    static const std::vector<std::string> s = {"AttackLeftA", "AttackRightA", "AttackTwoHand"};
    static const std::vector<std::string> x = {"AttackTwoHand", "AttackLeftA"};
    static const std::vector<std::string> b = {"MeleeHeavy_AttackLeftA", "MeleeHeavy_AttackRightA", "MeleeHeavy_AttackTwoHand", "MeleeHeavy_AttackBite"};
    static const std::vector<std::string> r = {"Scuttler_AttackTwoHand"};
    static const std::vector<std::string> c = {"CrawlAttackBite", "CrawlAttackRight"};
    switch (t) {
        case 's': return s;
        case 'x': return x;
        case 'b': return b;
        case 'r': return r;
        case 'c': return c;
        default: return w;
    }
}
}  // namespace

// ============================================================ carga ============================================================

int ZombieSystem::KeyId(const std::string& n) {
    auto it = keys_.find(n);
    if (it != keys_.end()) return it->second;
    int id = (int)keys_.size();
    keys_[n] = id;
    return id;
}

Texture2D ZombieSystem::Tex(const std::string& name) {
    auto it = texs_.find(name);
    if (it != texs_.end()) return it->second;
    Texture2D t = LoadTexture((root_ + "/zombies/textures/" + name + ".jpg").c_str());
    if (t.id > 0) {
        SetTextureWrap(t, TEXTURE_WRAP_REPEAT);
        SetTextureFilter(t, TEXTURE_FILTER_BILINEAR);
    }
    texs_[name] = t;
    return t;
}

bool ZombieSystem::LoadModel(const std::string& id) {
    const std::string base = root_ + "/zombies/meshes/zm_" + id;
    char* txt = LoadFileText((base + ".json").c_str());
    if (!txt) return false;
    std::string js(txt);
    UnloadFileText(txt);
    JVal j;
    if (!JsonParser::Parse(js, j)) { TraceLog(LOG_ERROR, "Zombies: json invalido em zm_%s", id.c_str()); return false; }
    auto bin = ReadAllBytes(base + ".bin");
    const int nV = (int)j.Num_("nV"), nI = (int)j.Num_("nI");
    if (nV <= 0 || bin.size() < size_t(nV) * 28 + size_t(nI) * 2) { TraceLog(LOG_ERROR, "Zombies: bin invalido em zm_%s", id.c_str()); return false; }

    Model M;
    const JVal* bones = j.Get("bones");
    const JVal* rest = j.Get("rest");
    const JVal* groups = j.Get("groups");
    if (!bones || !rest || !groups) return false;
    M.nb = (int)bones->arr.size();
    M.par.resize(M.nb);
    M.keyId.resize(M.nb);
    for (int i = 0; i < M.nb; i++) {
        M.par[i] = (int)bones->arr[i].Num_("p", -1);
        M.keyId[i] = KeyId(ZKey(bones->arr[i].Str_("n")));
        if (M.headBone < 0 && ZKey(bones->arr[i].Str_("n")).find("head") != std::string::npos) M.headBone = i;
        const std::string bn = bones->arr[i].Str_("n");
        auto has = [&](const char* k) { return bn.find(k) != std::string::npos; };
        if (has("Spine1")) M.zb.sp[0] = i; else if (has("Spine2")) M.zb.sp[1] = i; else if (has("Spine4")) M.zb.sp[2] = i;
        else if (has("Neck1")) M.zb.neck = i; else if (has("Head1")) M.zb.head = i;
        else if (has("L_UpperArm")) M.zb.lUp = i; else if (has("L_Forearm")) M.zb.lFo = i; else if (has("L_Hand")) M.zb.lHa = i;
        else if (has("R_UpperArm")) M.zb.rUp = i; else if (has("R_Forearm")) M.zb.rFo = i; else if (has("R_Hand")) M.zb.rHa = i;
    }
    M.restT.resize(M.nb);
    M.restQ.resize(M.nb);
    for (int i = 0; i < M.nb; i++) {
        auto r = [&](int k) { return (float)rest->arr[size_t(i) * 6 + k].num; };
        M.restT[i] = {r(0), r(1), r(2)};
        M.restQ[i] = QFromEulerZYX(r(3), r(4), r(5));
    }
    // matrizes inversas do repouso (bind)
    std::vector<M4> w(M.nb);
    M.inv.resize(M.nb);
    for (int i = 0; i < M.nb; i++) {
        M4 loc = M4FromTRS(M.restT[i], M.restQ[i], {1, 1, 1});
        w[i] = (M.par[i] >= 0) ? M4Mul(w[M.par[i]], loc) : loc;
        M.inv[i] = M4AffineInverse(w[i]);
    }

    // vértices
    size_t o = 0;
    const float* pos = (const float*)(bin.data() + o); o += size_t(nV) * 12;
    const float* uv = (const float*)(bin.data() + o); o += size_t(nV) * 8;
    const int8_t* n8 = (const int8_t*)(bin.data() + o); o += size_t(nV) * 4;
    const uint8_t* si = bin.data() + o; o += size_t(nV) * 4;
    const uint8_t* sw8 = bin.data() + o; o += size_t(nV) * 4;
    const uint16_t* idx = (const uint16_t*)(bin.data() + o);
    // (os ponteiros float/uint16 podem não estar alinhados em todas as plataformas: copia para vetores)
    std::vector<float> P(nV * 3), UV(nV * 2);
    std::memcpy(P.data(), pos, size_t(nV) * 12);
    std::memcpy(UV.data(), uv, size_t(nV) * 8);
    std::vector<uint16_t> I(nI);
    std::memcpy(I.data(), idx, size_t(nI) * 2);

    for (const JVal& g : groups->arr) {
        const int start = (int)g.Num_("start"), count = (int)g.Num_("count");
        std::vector<int> remap(nV, -1), src;
        std::vector<unsigned short> lidx(count);
        for (int k = 0; k < count; k++) {
            int v = I[start + k];
            if (remap[v] < 0) { remap[v] = (int)src.size(); src.push_back(v); }
            lidx[k] = (unsigned short)remap[v];
        }
        Group G;
        G.nv = (int)src.size();
        G.pos.resize(G.nv * 3); G.nor.resize(G.nv * 3); G.sw.resize(G.nv * 4); G.si.resize(G.nv * 4);
        Mesh m{};
        m.vertexCount = G.nv;
        m.triangleCount = count / 3;
        m.vertices = (float*)MemAlloc(G.nv * 3 * sizeof(float));
        m.normals = (float*)MemAlloc(G.nv * 3 * sizeof(float));
        m.texcoords = (float*)MemAlloc(G.nv * 2 * sizeof(float));
        m.colors = (unsigned char*)MemAlloc(G.nv * 4);
        m.indices = (unsigned short*)MemAlloc(count * sizeof(unsigned short));
        for (int k = 0; k < G.nv; k++) {
            int v = src[k];
            std::memcpy(&G.pos[k * 3], &P[v * 3], 12);
            float x = n8[v * 4], y = n8[v * 4 + 1], z = n8[v * 4 + 2], l = std::sqrt(x * x + y * y + z * z);
            if (l < 1e-6f) l = 1;
            G.nor[k * 3] = x / l; G.nor[k * 3 + 1] = y / l; G.nor[k * 3 + 2] = z / l;
            for (int c = 0; c < 4; c++) { G.si[k * 4 + c] = si[v * 4 + c]; G.sw[k * 4 + c] = sw8[v * 4 + c] / 255.f; }
            m.texcoords[k * 2] = UV[v * 2];
            m.texcoords[k * 2 + 1] = 1.0f - UV[v * 2 + 1];  // THREE.Texture usa flipY = true
        }
        std::memcpy(m.vertices, G.pos.data(), G.nv * 12);
        std::memcpy(m.normals, G.nor.data(), G.nv * 12);
        std::memset(m.colors, 255, G.nv * 4);
        std::memcpy(m.indices, lidx.data(), count * sizeof(unsigned short));
        UploadMesh(&m, true);
        G.mesh = m;
        G.tex = Tex(g.Str_("tex"));
        G.outP.resize(G.nv * 3); G.outN.resize(G.nv * 3); G.outC.resize(G.nv * 4);
        M.groups.push_back(std::move(G));
    }
    models_[id] = std::move(M);
    return true;
}

int ZombieSystem::ClipIndex(const std::string& name) {
    auto it = clipIdx_.find(name);
    if (it != clipIdx_.end()) return it->second;
    clipIdx_[name] = -1;
    const std::string base = root_ + "/zombies/anims/" + name;
    char* txt = LoadFileText((base + ".json").c_str());
    if (!txt) return -1;
    std::string js(txt);
    UnloadFileText(txt);
    JVal j;
    if (!JsonParser::Parse(js, j)) return -1;
    auto bin = ReadAllBytes(base + ".bin");
    const JVal* nodes = j.Get("nodes");
    const JVal* par = j.Get("par");
    const int n = (int)j.Num_("n"), nb = nodes ? (int)nodes->arr.size() : 0;
    if (n <= 0 || nb <= 0 || bin.size() < size_t(n) * nb * 24) return -1;
    const bool loop = EndsWith(name, "Idle") || EndsWith(name, "Bored") || EndsWith(name, "Eating") || EndsWith(name, "WalkF") ||
                      EndsWith(name, "RunF") || EndsWith(name, "CrawlF") || EndsWith(name, "Loop");
    const int m = n + (loop ? 1 : 0);
    Clip C;
    C.name = name;
    C.dur = (m - 1) / kFps;
    for (int i = 0; i < nb; i++) {
        auto kit = keys_.find(ZKey(nodes->arr[i].str));
        if (kit == keys_.end()) continue;  // osso que nenhum modelo tem
        Track T;
        T.key = kit->second;
        T.q.resize(m);
        T.p.resize(m);
        bool mv = par && par->arr[i].num < 0;
        for (int f = 0; f < m; f++) {
            size_t off = (size_t(f % n) * nb + i) * 24;
            float e[6];
            std::memcpy(e, bin.data() + off, 24);
            Q4 q = QFromEulerZYX(e[3], e[4], e[5]);
            if (f > 0 && QDot(q, T.q[f - 1]) < 0) q = {-q.x, -q.y, -q.z, -q.w};
            T.q[f] = q;
            T.p[f] = {e[0], e[1], e[2]};
        }
        for (int f = 1; f < m && !mv; f++) {
            if (std::fabs(T.p[f].x - T.p[0].x) > .01f || std::fabs(T.p[f].y - T.p[0].y) > .01f || std::fabs(T.p[f].z - T.p[0].z) > .01f) mv = true;
        }
        T.hasPos = mv;
        C.tracks.push_back(std::move(T));
    }
    C.ok = true;
    clips_.push_back(std::move(C));
    clipIdx_[name] = (int)clips_.size() - 1;
    return clipIdx_[name];
}

bool ZombieSystem::Load(const std::string& assetsRoot, const MapSF& map) {
    Unload();
    root_ = assetsRoot;
    map_ = &map;
    types_ = {
        {'w', 3, 3.3f, 1.0f, 5, 1.1f, .38f, 1.0f, 18, 1.3f, 1.85f, {"01", "03", "04", "09", "11", "12", "13", "17", "22", "19", "14"}, "COMUM", WHITE, 0xffffff},
        {'r', 5, 5.4f, 1.8f, 8, .7f, .26f, .95f, 30, 1.6f, 1.5f, {"17", "22", "04"}, "HUNTER", Color{0x3d, 0x8b, 0xff, 255}, 0xb5cbff},
        {'b', 40, 4.4f, 1.5f, 24, 1.8f, .6f, 1.5f, 55, 3.14f, 1.85f, {"16", "20", "12"}, "TANK", Color{0xff, 0x3b, 0x30, 255}, 0xffa090},
        {'x', 3, 2.1f, .9f, 4, 1.2f, .4f, 1.05f, 22, 1.3f, 1.85f, {"14", "13"}, "BOOMER", Color{0xe6, 0xe0, 0x4a, 255}, 0xd6e68a},
        {'c', 2, 4.6f, 1.2f, 6, .9f, .35f, 1.0f, 20, 1.5f, .8f, {"10"}, "CRAWLER", Color{0xc7, 0x7d, 0xff, 255}, 0xe0cfff},
        {'s', 4, 3.6f, 1.0f, 5, 1.2f, .38f, 1.0f, 35, 2.2f, 1.85f, {"01", "05"}, "SCREAMER", Color{0xff, 0x7a, 0xd9, 255}, 0xffc8ee},
    };
    std::vector<std::string> ids;
    for (auto& t : types_)
        for (auto& m : t.mdl)
            if (std::find(ids.begin(), ids.end(), m) == ids.end()) ids.push_back(m);
    for (auto& id : ids)
        if (!LoadModel(id)) { TraceLog(LOG_ERROR, "Zombies: falha ao carregar o modelo %s", id.c_str()); Unload(); return false; }
    // mapa chave -> osso de cada modelo
    const int nk = (int)keys_.size();
    for (auto& kv : models_) {
        kv.second.byKey.assign(nk, -1);
        for (int i = 0; i < kv.second.nb; i++) kv.second.byKey[kv.second.keyId[i]] = i;
    }
    for (const char* c : kAllClips) ClipIndex(c);
    mat_ = LoadMaterialDefault();
    nav_.Build(map);
    z_.clear();
    Reset("");
    loaded_ = true;
    TraceLog(LOG_INFO, "Zombies: %d modelos, %d animacoes", (int)models_.size(), (int)clips_.size());
    return true;
}

void ZombieSystem::Unload() {
    for (auto& kv : models_)
        for (auto& g : kv.second.groups) UnloadMesh(g.mesh);
    models_.clear();
    for (auto& kv : texs_)
        if (kv.second.id > 0) UnloadTexture(kv.second);
    texs_.clear();
    if (loaded_) {
        mat_.maps[MATERIAL_MAP_DIFFUSE].texture.id = 0;
        UnloadMaterial(mat_);
    }
    clips_.clear();
    clipIdx_.clear();
    keys_.clear();
    z_.clear();
    loaded_ = false;
}

void ZombieSystem::Reset(const std::string& msg) {
    z_.clear();
    vomP_.clear();
    vomS_.clear();
    puffs_.clear();
    wave = 0; toSpawn_ = 0; wvT_ = 5; left = 0; cd = 0; bileT_ = 0;
    clr_ = false;
    feed.clear();
    if (!msg.empty()) AddFeed(msg);
}

void ZombieSystem::AddFeed(const std::string& s) {
    feed.push_back({s, 5.0f});
    if (feed.size() > 4) feed.erase(feed.begin());
}

int ZombieSystem::AliveCount() const {
    int a = 0;
    for (const auto& z : z_)
        if (!z.d || z.fk) a++;
    return a;
}

// ============================================================ animação ============================================================

void ZombieSystem::EvalAct(const ZAct& a, const Model& m, std::vector<V3>& T, std::vector<Q4>& Q) const {
    T = m.restT;
    Q = m.restQ;
    if (a.clip < 0) return;
    const Clip& c = clips_[a.clip];
    for (const Track& tr : c.tracks) {
        if (tr.key >= (int)m.byKey.size()) continue;
        int bi = m.byKey[tr.key];
        if (bi < 0) continue;
        const int nf = (int)tr.q.size();
        float f = std::max(0.f, std::min(a.t * kFps, (float)(nf - 1)));
        int i0 = (int)f, i1 = std::min(i0 + 1, nf - 1);
        float u = f - i0;
        Q[bi] = QSlerp(tr.q[i0], tr.q[i1], u);
        if (tr.hasPos)
            T[bi] = {tr.p[i0].x + (tr.p[i1].x - tr.p[i0].x) * u, tr.p[i0].y + (tr.p[i1].y - tr.p[i0].y) * u, tr.p[i0].z + (tr.p[i1].z - tr.p[i0].z) * u};
    }
}

void ZombieSystem::Play(Zombie& z, const ZPick& p) {
    int c = ClipIndex(p.name);
    if (c < 0) return;
    if (z.cur.clip == c) {
        z.cur.ts = p.ts;
        if (z.rxRestart && p.once) { z.cur.t = 0; z.cur.done = false; }  // outro tiro: o clipe de dor recomeça
        z.rxRestart = false;
        return;
    }
    z.rxRestart = false;
    if (z.cur.clip >= 0) { z.prev = z.cur; z.fadeD = std::max(0.01f, p.f); z.fadeT = 0; }
    else z.prev.clip = -1;
    z.cur = ZAct{};
    z.cur.clip = c;
    z.cur.ts = p.ts;
    z.cur.once = p.once;
}

ZPick ZombieSystem::Pick(Zombie& z, int st, const ZType& T) {
    const char t = z.t;
    const std::string Z = "ZombieStandard_";
    const float sm = z.sm;
    ZPick p;
    if (st == 9) {
        p.once = true; p.f = .08f;
        if (t == 'x') { p.name = "Burster_AttackBurst"; p.ts = 1.5f; return p; }
        if (t == 'c') { p.name = Z + "CrawlDeath" + (z.dk % 2 ? 'B' : 'F'); return p; }
        p.name = std::string((t == 'r' && z.dk < 2) ? "Scuttler_Death" : (Z + "Death")) + "FBLR"[z.dk & 3];
        return p;
    }
    if (st == 3) {
        const auto& set = AttackSet(t);
        std::string a = set[(z.id + (z.sa | 0) * 3 + (int)(R01() * 8)) % set.size()];
        if (a.find('_') == std::string::npos) a = Z + a;
        int ci = ClipIndex(a);
        p.name = a; p.once = true; p.f = .07f;
        p.ts = ci >= 0 ? std::max(.8f, std::min(2.4f, .55f * clips_[ci].dur / T.wu)) : 1.f;
        return p;
    }
    if (st == 4 && (t == 'w' || t == 's' || t == 'x')) {  // golpe vindo de onde? (Euphoria: reage para o lado certo)
        static const char* kDir[4] = {"HitFront", "HitBack", "HitLeftSide", "HitRightSide"};
        p.name = Z + kDir[z.hitDir & 3];
        p.once = true; p.ts = 1.2f; p.f = .05f;
        return p;
    }
    if (st == 4 || st == 11) {
        bool hd = st == 11;
        p.name = t == 'c' ? Z + (hd ? "CrawlHitHead" : "CrawlHitFront") : t == 'r' ? std::string("Scuttler_") + (hd ? "HitHead" : "HitFront")
               : t == 'b' ? std::string("MeleeHeavy_") + (hd ? "HitHead" : "HitFront") : Z + (hd ? "HitHead" : "HitFront");
        p.once = true; p.ts = 1.2f; p.f = .05f;
        return p;
    }
    if (st == 5) { p.name = Z + "Jump"; p.once = true; p.ts = 1.45f; p.f = .08f; return p; }
    if (st == 7) { p.name = "Screamer_AttackScreamerIn"; p.once = true; p.ts = t == 's' ? .8f : 1.3f; p.f = .1f; return p; }
    if (st == 10) { p.name = Z + "RisingUp"; p.once = true; p.ts = 1.15f; p.f = .1f; return p; }
    if (st == 12) { p.name = "Vomiter_AttackVomit"; p.once = true; p.ts = 1.6f; p.f = .1f; return p; }
    if (st == 2 || st == 1 || st == 6) {
        bool w = st != 2;
        if (t == 'c') { p.name = Z + "CrawlF"; p.ts = std::max(.6f, sm / 2.4f); return p; }
        if (t == 'r') { p.name = w ? "Scuttler_WalkF" : "Scuttler_RunF"; p.ts = std::max(.6f, sm / (w ? 1.8f : 5.f)); return p; }
        if (t == 'b') { p.name = "MeleeHeavy_WalkF"; p.ts = std::max(.6f, sm / 2.7f); return p; }
        if (!w && sm > 2.6f && t != 'x') { p.name = Z + "RunF"; p.ts = std::max(.7f, std::min(1.6f, sm / 3.6f)); return p; }
        p.name = Z + "WalkF"; p.ts = std::max(.6f, std::min(2.f, sm / (w ? 1.1f : 1.7f)));
        return p;
    }
    if (t == 'c') p.name = Z + "CrawlIdle";
    else if (t == 'r') p.name = "Scuttler_StandIdle";
    else if (t == 'b') p.name = "MeleeHeavy_StandIdle";
    else p.name = z.id % 7 == 0 ? Z + "Eating" : (z.id % 4 == 0 ? Z + "Bored" : Z + "StandIdle");
    return p;
}

void ZombieSystem::Advance(Zombie& z, float dt) {
    auto adv = [&](ZAct& a) {
        if (a.clip < 0) return;
        float dur = clips_[a.clip].dur;
        a.t += dt * a.ts;
        if (a.once) { if (a.t >= dur) { a.t = dur; a.done = true; } }
        else if (dur > 0) a.t = std::fmod(a.t, dur);
    };
    adv(z.cur);
    adv(z.prev);
    z.fadeT += dt;
    if (z.prev.clip >= 0 && z.fadeT >= z.fadeD) z.prev.clip = -1;
}

void ZombieSystem::Pose(Zombie& z, float time, std::vector<M4>& J, M4& base) {
    const ZType* Tp = &types_[0];
    for (auto& t : types_) if (t.c == z.t) Tp = &t;
    const Model& M = models_.at(Tp->mdl[z.model]);
    std::vector<V3> T, T2;
    std::vector<Q4> Q, Q2;
    EvalAct(z.cur, M, T, Q);
    if (z.prev.clip >= 0 && z.fadeD > 0) {
        float w = std::min(1.f, z.fadeT / z.fadeD);
        EvalAct(z.prev, M, T2, Q2);
        for (int i = 0; i < M.nb; i++) {
            Q[i] = QSlerp(Q2[i], Q[i], w);
            T[i] = {T2[i].x + (T[i].x - T2[i].x) * w, T2[i].y + (T[i].y - T2[i].y) * w, T2[i].z + (T[i].z - T2[i].z) * w};
        }
    }
    if ((z.rx.Active() || (z.d && z.rx.Dying())) && M.zb.ok() && !(z.d && !z.rx.Dying())) {
        // reação a tiro por cima da animação: tronco/pescoço estalam, mãos vão ao ferimento (menos durante ataque/vômito/grito)
        const bool busy = !z.d && (z.st == 3 || z.st == 7 || z.st == 12 || z.st == 5);
        BIK::ApplyPose(M.par, T, Q, M.zb, z.rx.pose(), busy ? 0.f : 1.f);
    }
    const float bs = z.sc;
    float sx = bs, sz = bs;
    if (z.t == 'x') {
        float br = 1.f + .05f * std::sin(time * 3.f + z.id);
        sx = bs * 1.4f * br;
        sz = bs * 1.45f * br;
    }
    const float gy = map_->HeightAt(z.x, z.z);
    base = M4Mul(M4Translate({z.x, gy, z.z}), M4Mul(M4RotY(z.yaw), M4Mul(M4Scale3(sx, bs, sz), M4Mul(M4Mul(M4RotY(kPi), M4RotX(-kPi / 2)), M4Scale3(kTS, kTS, kTS)))));
    std::vector<M4> w(M.nb);
    J.resize(M.nb);
    for (int i = 0; i < M.nb; i++) {
        M4 loc = M4FromTRS(T[i], QNormalize(Q[i]), {1, 1, 1});
        w[i] = (M.par[i] >= 0) ? M4Mul(w[M.par[i]], loc) : loc;
        J[i] = M4Mul(base, M4Mul(w[i], M.inv[i]));
    }
    if (M.headBone >= 0) z.head = M4Point(base, {w[M.headBone].m[12], w[M.headBone].m[13], w[M.headBone].m[14]});
}

void ZombieSystem::Draw(const Camera3D& cam, float time) {
    if (!loaded_ || !enabled) return;
    frame_++;
    const V3 L = {0.35f, 0.8f, 0.45f};
    const float ll = std::sqrt(Dot(L, L));
    const V3 Ln{L.x / ll, L.y / ll, L.z / ll};
    V3 cf{cam.target.x - cam.position.x, cam.target.y - cam.position.y, cam.target.z - cam.position.z};
    float cfl = std::sqrt(Dot(cf, cf));
    if (cfl > 1e-4f) cf = {cf.x / cfl, cf.y / cfl, cf.z / cfl};
    std::vector<M4> J;
    rlDisableBackfaceCulling();  // DoubleSide no JS
    for (Zombie& z : z_) {
        float dx = z.x - cam.position.x, dz = z.z - cam.position.z, dist = std::sqrt(dx * dx + dz * dz);
        if (dist > 80.f) continue;
        if (dist > 7.f && (dx * cf.x + dz * cf.z) / dist < -0.35f) continue;  // atrás da câmera
        const ZType* Tp = &types_[0];
        for (auto& t : types_) if (t.c == z.t) Tp = &t;
        M4 base;
        Pose(z, time, J, base);
        Model& M = models_[Tp->mdl[z.model]];
        const float tr = Ch(Tp->tint, 16) / 255.f, tg = Ch(Tp->tint, 8) / 255.f, tb = Ch(Tp->tint, 0) / 255.f;
        for (Group& g : M.groups) {
            for (int v = 0; v < g.nv; v++) {
                V3 p0{g.pos[v * 3], g.pos[v * 3 + 1], g.pos[v * 3 + 2]}, n0{g.nor[v * 3], g.nor[v * 3 + 1], g.nor[v * 3 + 2]};
                V3 ap{0, 0, 0}, an{0, 0, 0};
                for (int k = 0; k < 4; k++) {
                    float w = g.sw[v * 4 + k];
                    if (w <= 0.f) continue;
                    int j = g.si[v * 4 + k];
                    if (j >= M.nb) continue;
                    V3 q = M4Point(J[j], p0), d = M4Dir(J[j], n0);
                    ap.x += q.x * w; ap.y += q.y * w; ap.z += q.z * w;
                    an.x += d.x * w; an.y += d.y * w; an.z += d.z * w;
                }
                float al = std::sqrt(Dot(an, an));
                if (al > 1e-8f) { an.x /= al; an.y /= al; an.z /= al; }
                g.outP[v * 3] = ap.x; g.outP[v * 3 + 1] = ap.y; g.outP[v * 3 + 2] = ap.z;
                g.outN[v * 3] = an.x; g.outN[v * 3 + 1] = an.y; g.outN[v * 3 + 2] = an.z;
                float lam = std::max(0.f, an.x * Ln.x + an.y * Ln.y + an.z * Ln.z);
                float sh = std::min(1.f, .5f + .6f * lam);
                g.outC[v * 4] = (unsigned char)(sh * tr * 255.f);
                g.outC[v * 4 + 1] = (unsigned char)(sh * tg * 255.f);
                g.outC[v * 4 + 2] = (unsigned char)(sh * tb * 255.f);
                g.outC[v * 4 + 3] = 255;
            }
            UpdateMeshBuffer(g.mesh, 0, g.outP.data(), g.nv * 3 * (int)sizeof(float), 0);
            UpdateMeshBuffer(g.mesh, 2, g.outN.data(), g.nv * 3 * (int)sizeof(float), 0);
            UpdateMeshBuffer(g.mesh, 3, g.outC.data(), g.nv * 4, 0);
            mat_.maps[MATERIAL_MAP_DIFFUSE].texture = g.tex;
            DrawMesh(g.mesh, mat_, MatrixIdentity());
        }
        if (z.t != 'w' && !z.d) {  // anel no chão identifica o especial
            Vector3 c{z.x, map_->HeightAt(z.x, z.z) + .06f, z.z};
            Color col = Tp->col;
            col.a = 150;
            DrawCircle3D(c, .95f, Vector3{1, 0, 0}, 90.f, col);
            DrawCircle3D(c, .7f, Vector3{1, 0, 0}, 90.f, col);
        }
    }
    rlEnableBackfaceCulling();

    // vômito, respingos e fumaça da explosão do boomer
    for (const auto& p : vomP_) {
        float u = p.l / p.L;
        Color c = p.kind == 0 ? Color{255, 255, 200, 255} : p.kind == 1 ? Color{230, 238, 154, 255} : Color{200, 212, 90, 255};
        c.a = (unsigned char)(std::min(1.f, u * 2.2f) * 255);
        DrawSphereEx(Vector3{p.p.x, p.p.y, p.p.z}, p.sz * (1 + (1 - u) * .8f) * .5f, 4, 4, c);
    }
    for (const auto& s : vomS_) {
        Color c{150, 170, 40, (unsigned char)(std::min(.9f, s.l / s.L * 1.8f) * 255)};
        DrawCylinder(Vector3{s.p.x, s.p.y + .03f, s.p.z}, s.s * .5f, s.s * .5f, .01f, 10, c);
    }
    for (const auto& p : puffs_) {
        float u = p.l / p.L;
        Color c{Ch(p.col, 16), Ch(p.col, 8), Ch(p.col, 0), (unsigned char)(std::min(1.f, u * 1.5f) * 255)};
        DrawSphereEx(Vector3{p.p.x, p.p.y, p.p.z}, .12f + (1 - u) * .3f, 4, 4, c);
    }
}

void ZombieSystem::DrawLabels(const Camera3D& cam) const {
    if (!enabled) return;
    for (const Zombie& z : z_) {
        if (z.t == 'w' || z.d) continue;
        float dx = z.x - cam.position.x, dz = z.z - cam.position.z;
        if (dx * dx + dz * dz > 120.f * 120.f) continue;
        const ZType* Tp = &types_[0];
        for (auto& t : types_) if (t.c == z.t) Tp = &t;
        Vector3 p{z.x, map_->HeightAt(z.x, z.z) + (z.t == 'c' ? 1.2f : (z.t == 'b' ? 2.9f : 2.25f)), z.z};
        Vector3 fw{cam.target.x - cam.position.x, cam.target.y - cam.position.y, cam.target.z - cam.position.z};
        if ((p.x - cam.position.x) * fw.x + (p.y - cam.position.y) * fw.y + (p.z - cam.position.z) * fw.z <= 0) continue;
        Vector2 s = GetWorldToScreen(p, cam);
        int w = MeasureText(Tp->nm, 16);
        DrawText(Tp->nm, (int)s.x - w / 2, (int)s.y, 16, Tp->col);
    }
}

// ============================================================ IA ============================================================

bool ZombieSystem::Los3(float ax, float az, float bx, float bz, float ya, float yb) const {
    float dx = bx - ax, dz = bz - az, d = std::sqrt(dx * dx + dz * dz);
    int n = (int)std::ceil(d / .25f);
    for (int s = 1; s < n; s++) {
        float u = (float)s / n;
        if (map_->PointInBox(ax + dx * u, ya + (yb - ya) * u, az + dz * u)) return false;
    }
    return true;
}

bool ZombieSystem::ZWall(float ax, float az, float bx, float bz) const {
    float d = std::hypot(bx - ax, bz - az);
    if (d < 1.2f) return false;
    int n = std::max(3, (int)std::ceil(d / .3f));
    for (int s = 1; s < n; s++) {
        float u = (float)s / n, x = ax + (bx - ax) * u, z = az + (bz - az) * u;
        if (std::hypot(x - ax, z - az) < .4f || std::hypot(x - bx, z - bz) < .4f) continue;
        if (nav_.NearBox(x, z, .08f)) return true;
    }
    return false;
}

XZ ZombieSystem::NavWp(Zombie& e, float tx, float tz, float dt) {
    const float ex = e.x, ez = e.z, d = std::hypot(tx - ex, tz - ez);
    if (d < 1.3f) { e.np.clear(); return {tx, tz}; }
    if (e.nwg > 0) { e.nwg -= dt; return {ex + e.nwx * 3, ez + e.nwz * 3}; }  // destravar: guinada aleatória
    e.nlt -= dt; e.nrt -= dt; e.nct -= dt;
    if (e.nlt <= 0) { e.nlt = .1f + R01() * .08f; e.nlos = d < 50 && nav_.Los(ex, ez, tx, tz); }
    e.nst += dt;
    if (e.nst > .9f) {
        float mvd = std::hypot(ex - (e.nHasS ? e.nsx : ex), ez - (e.nHasS ? e.nsz : ez));
        e.nsx = ex; e.nsz = ez; e.nst = 0; e.nHasS = true;
        if (mvd < .35f) {
            e.nrt = 0; e.nct = 0; e.nlos = false; e.nlt = .6f; e.nbk++;
            if (!e.np.empty() && e.ni < (int)e.np.size() - 1) e.ni++;
            if (e.nbk >= 2) { e.nbk = 0; float wa = R01() * 6.283f; e.nwx = std::sin(wa); e.nwz = std::cos(wa); e.nwg = .5f; }
        } else e.nbk = 0;
    }
    if (e.nlos) { e.np.clear(); return {tx, tz}; }
    bool far = e.np.empty() || std::hypot(tx - e.ngx, tz - e.ngz) > std::max(2.5f, d * .12f);
    if (e.np.empty() || e.nrt <= 0 || (far && e.nct <= 0)) {
        if (pathBudget_ > 0) {
            pathBudget_--;
            if (!nav_.Path(ex, ez, tx, tz, e.np)) e.np.clear();
            e.ni = 1; e.ngx = tx; e.ngz = tz; e.nrt = .9f + R01() * .7f; e.nct = .35f;
        }
    }
    if (e.np.size() < 2) return {tx, tz};
    int i = std::max(1, e.ni);
    while (i < (int)e.np.size() - 1 && std::hypot(e.np[i].x - ex, e.np[i].z - ez) < .9f) i++;
    e.ni = i;
    int bi = i;
    for (int q = std::min((int)e.np.size() - 1, i + 3); q > i; q--)
        if (std::hypot(e.np[q].x - ex, e.np[q].z - ez) < 14 && nav_.Los(ex, ez, e.np[q].x, e.np[q].z)) { bi = q; break; }
    return e.np[bi];
}

void ZombieSystem::ZNoise(float x, float z, float r) {
    for (auto& q : z_) {
        if (q.d || q.al) continue;
        float d = std::hypot(q.x - x, q.z - z);
        if (d < r && R01() < (d < r * .55f ? 1.f : 1.6f * (1 - d / r) + .1f)) {
            float t = .08f + d * .005f + R01() * .35f;
            if (q.alD < 0 || t < q.alD) q.alD = t;
        }
    }
}

void ZombieSystem::ZAlert(Zombie& q) {
    if (q.al) return;
    q.al = true; q.calm = false;
    if (q.t == 'w' && R01() < .3f) q.scr = .6f;
    if (q.t == 's') {
        q.scr = 1.3f;
        ZNoise(q.x, q.z, 55);
        for (auto& o : z_)
            if (!o.d && std::hypot(o.x - q.x, o.z - q.z) < 40) { o.al = true; o.calm = false; o.rage = 7; }
        AddFeed("Screamer! A horda ficou furiosa!");
    }
    for (auto& o : z_) {  // o grito acorda os vizinhos (efeito dominó)
        if (&o == &q || o.d || o.al) continue;
        if (std::hypot(o.x - q.x, o.z - q.z) < 12 && o.alD < 0) o.alD = .25f + R01() * .5f;
    }
}

void ZombieSystem::ZBoom(Zombie& z) {
    if (z.boom) return;
    z.boom = true; z.d = true; z.dt = 0; z.hp = 0;
    if (onBoom) onBoom();
    for (const Target& t : tg_) {
        if (t.dead) continue;
        float d = std::hypot(t.x - z.x, t.z - z.z);
        if (d < 5.5f) { curTid_ = t.id; ZHurt(10 * (1 - d / 5.5f) + 2, 0, 0); Bile(t.id, 7.f); }
    }
    curTid_ = 0;
    for (auto& o : z_)
        if (!o.d && std::hypot(o.x - z.x, o.z - z.z) < 45) { o.al = true; o.calm = false; }
    float gy = map_->HeightAt(z.x, z.z) + .8f;
    for (int i = 0; i < 26; i++) {
        float a = R01() * 6.283f, sp = 2 + R01() * 6;
        puffs_.push_back({{z.x, gy, z.z}, {std::cos(a) * sp, R01() * 5, std::sin(a) * sp}, .6f, .6f, 0xe6e04a});
    }
}

void ZombieSystem::ZDamage(Zombie& z, float dmg, bool head) {
    if (z.d && !z.fk) return;
    const ZType* Tp = &types_[0];
    for (auto& t : types_) if (t.c == z.t) Tp = &t;
    const ZType& T = *Tp;
    if (!z.fk) {  // reação a tiro (hit_react.hpp)
        float ux = z.x - shx_, uz = z.z - shz_, ul = std::hypot(ux, uz);
        HR::HitIn h;
        h.dx = ul > 1e-4f ? ux : -std::sin(z.yaw) * -1.f; h.dz = ul > 1e-4f ? uz : -std::cos(z.yaw) * -1.f;
        h.yaw = z.yaw;
        const float H = std::max(0.5f, T.hh * T.sc * (z.st == 6 ? .8f : 1.f));
        h.h01 = hitY_ >= 0 ? std::max(0.f, std::min(1.f, (hitY_ - map_->HeightAt(z.x, z.z)) / H)) : (head ? 0.9f : 0.55f);
        h.lat = hitLat_;
        h.dmg = std::min(2.f, dmg);
        h.lethal = z.hp - dmg <= 0 && z.t != 'x';
        h.armed = false;
        h.moving = z.sm > 1.f;
        z.rx.tune.strength = z.t == 'b' ? 0.45f : (z.t == 'r' ? 0.8f : 1.f);
        z.rx.tune.kneesChance = 0;       // (sem clipe de joelhos nos zumbis)
        z.rx.tune.lastStandChance = 0;
        z.rx.tune.holdTime = z.t == 'b' ? 1.5f : 3.0f;
        z.rx.Seed((uint32_t)z.id * 2654435761u + (uint32_t)(kills * 31 + pts));
        z.rx.Hit(h);
        const float fx = -std::sin(z.yaw), fz = -std::cos(z.yaw), rx2 = std::cos(z.yaw), rz2 = -std::sin(z.yaw);
        const float dl = std::max(1e-4f, std::hypot(h.dx, h.dz)), cf = (h.dx * fx + h.dz * fz) / dl, cr = (h.dx * rx2 + h.dz * rz2) / dl;
        z.hitDir = cf > 0.55f ? 1 : (cf < -0.55f ? 0 : (cr > 0 ? 2 : 3));  // bala indo para a direita do corpo = veio do lado esquerdo
        z.rxRestart = true;
        z.ls = -2;  // força escolher o clipe de novo
    }
    if (z.fk) { z.fk = false; z.rv = true; z.hp = 0; } else z.hp -= dmg;
    if (z.hp <= 0) {
        if (z.t == 'w' && !z.rv && !head && wave >= 3 && R01() < .12f) {  // finge de morto e levanta de novo
            z.rv = true; z.fk = true; z.d = true; z.dt = 0; z.dk = (int)(R01() * 4); z.hasPj = false;
            z.hp = T.hp * (1 + wave * .1f) * .5f;
            return;
        }
        z.d = true; z.dt = 0; z.fk = false; z.dk = (int)(R01() * 4); z.hasPj = false;
        kills++;
        pts += head ? 100 : 60;
        if (onKill && curShooter_ == 0) onKill(head);
        if (z.t == 'x') ZBoom(z);
        return;
    }
    ZAlert(z);
    bool nr = std::hypot(z.x - shx_, z.z - shz_) < 2.6f;  // colado em você: não é empurrado nem interrompido fácil
    if (z.atk > 0 && !head && z.t != 'x' && R01() < .7f) return;  // segura o golpe em andamento
    z.atk = 0; z.vom = 0;
    float ux = z.x - shx_, uz = z.z - shz_, ul = std::hypot(ux, uz);
    if (ul < 1e-4f) ul = 1;
    float kb = (z.t == 'b' ? .08f : .3f) * std::min(3.f, dmg) * (nr ? .25f : 1.f);
    z.x += ux / ul * kb; z.z += uz / ul * kb;
    z.stg = (z.t == 'b' ? .1f : (z.t == 'r' ? .16f : (dmg >= 2 ? .42f : .26f))) * (nr ? .5f : 1.f);
    z.hit = head ? 11 : 4;
    if (z.t == 'r' && z.hasPj) z.hasPj = false;
}

bool ZombieSystem::BulletHit(const V3& p, float dmg) {
    if (!enabled) return false;
    SetShooter(0);
    for (auto& z : z_) {
        if (z.d && !z.fk) continue;
        const ZType* Tp = &types_[0];
        for (auto& t : types_) if (t.c == z.t) Tp = &t;
        const ZType& T = *Tp;
        float gy = map_->HeightAt(z.x, z.z), H = T.hh * T.sc * (z.st == 6 ? .8f : 1.f);
        float r = (z.t == 'x' ? .85f : (z.t == 'c' ? .55f : .6f)) * T.sc;
        if (std::hypot(p.x - z.x, p.z - z.z) < r && p.y > gy && p.y < gy + H) {
            bool head = p.y > gy + H * .8f;
            if (client_) { if (onClientHit) onClientHit(z.id, dmg * (head ? 3.f : 1.f), head); return true; }
            pts += 10;
            hitY_ = p.y;
            hitLat_ = (p.x - z.x) * std::cos(z.yaw) + (p.z - z.z) * -std::sin(z.yaw);
            ZDamage(z, dmg * (head ? 3.f : 1.f), head);
            hitY_ = -1; hitLat_ = 0;
            return true;
        }
    }
    return false;
}

void ZombieSystem::MeleeHit(float px, float pz, float yaw, float rng, float dmg) {
    if (!enabled) return;
    float fx = -std::sin(yaw), fz = -std::cos(yaw);
    SetShooter(0);
    for (auto& z : z_) {
        if (z.d) continue;
        const ZType* Tp = &types_[0];
        for (auto& t : types_) if (t.c == z.t) Tp = &t;
        float dx = z.x - px, dz = z.z - pz, d = std::hypot(dx, dz);
        if (d < 1e-4f) d = 1;
        if (d < rng + .4f * Tp->sc && (dx * fx + dz * fz) / d > .3f) {
            if (client_) { if (onClientHit) onClientHit(z.id, dmg, false); continue; }
            pts += 10; ZDamage(z, dmg, false);
        }
    }
}

void ZombieSystem::PushAt(float px, float pz, float yaw) {
    if (!enabled) return;
    if (client_) { if (onClientPush) onClientPush(px, pz, yaw); return; }
    float fx = -std::sin(yaw), fz = -std::cos(yaw);
    for (auto& z : z_) {
        if (z.d) continue;
        float dx = z.x - px, dz = z.z - pz, d = std::hypot(dx, dz);
        if (d < 1e-4f) d = 1;
        if (d > 2.6f || (dx * fx + dz * fz) / d < .2f) continue;
        float k = z.t == 'b' ? .35f : (z.t == 'r' ? .8f : 1.f);
        z.pvx = dx / d * 6.5f * k; z.pvz = dz / d * 6.5f * k;
        z.stg = std::max(z.stg, z.t == 'b' ? .3f : .55f);
        z.hit = 4; z.atk = 0; z.vom = 0; z.hasPj = false; z.cd = std::max(z.cd, .7f);
        ZAlert(z);
    }
}

// ---------- ondas ----------
void ZombieSystem::StartWave() {
    wave++;
    toSpawn_ = (float)std::min(70, (int)std::lround(5 + wave * 4));
    wvT_ = 6;
    tanks_ = (wave % 5 == 0) ? (1 + wave / 10) : 0;
    horde_ = (wave % 3 == 0);
    clr_ = false;
    AddFeed("Onda " + std::to_string(wave) + "!" + (horde_ ? " HORDA!" : "") + (tanks_ ? " TANK!" : ""));
}

void ZombieSystem::SpawnZ() {
    float r = R01();
    int w = wave;
    float hc = w >= 2 ? std::min(.03f * w + .02f, .14f) : 0, xc = w >= 3 ? std::min(.025f * w, .11f) : 0,
          cc = w >= 4 ? std::min(.02f * w, .1f) : 0, sc2 = w >= 5 ? std::min(.012f * w, .06f) : 0;
    char t = 'w';
    if (tanks_ > 0 && (toSpawn_ <= tanks_ || R01() < .2f)) { t = 'b'; tanks_--; }
    else if (r < hc) t = 'r';
    else if (r < hc + xc) t = 'x';
    else if (r < hc + xc + cc) t = 'c';
    else if (r < hc + xc + cc + sc2) t = 's';
    std::vector<const Target*> av;
    for (const Target& t : tg_) if (!t.dead) av.push_back(&t);
    if (av.empty()) return;
    const Target& pt = *av[(size_t)(R01() * av.size()) % av.size()];
    const float ax = pt.x, az = pt.z;
    float x = ax, z = az;
    bool ok = false;
    for (int i = 0; i < 80 && !ok; i++) {
        float a = R01() * 6.283f, rr = (i < 50 ? 40.f : 22.f) + R01() * (i < 50 ? 55.f : 25.f);
        x = ax + std::sin(a) * rr; z = az + std::cos(a) * rr;
        ok = map_->IsFree(x, z, 1.f);
        for (const Target* t : av) if (std::hypot(t->x - x, t->z - z) < 24) ok = false;
    }
    if (!ok && !map_->FindNear(ax + 30, az + 30, 1.f, 70.f, x, z)) {
        for (int i = 0; i < 200 && !ok; i++) {
            x = MapSF::X0 + R01() * (MapSF::X1 - MapSF::X0); z = MapSF::Z0 + R01() * (MapSF::Z1 - MapSF::Z0);
            ok = map_->IsFree(x, z, 1.5f);
        }
    }
    const ZType* Tp = &types_[0];
    for (auto& tt : types_) if (tt.c == t) Tp = &tt;
    Zombie q;
    q.id = nextId_++;
    q.t = t;
    q.x = q.px = q.stx = x; q.z = q.pz = q.stz = z;
    q.hy = q.yaw = q.tyaw = R01() * 6.28f;
    q.hp = Tp->hp * (1 + wave * .1f);
    q.model = (q.id * 7 + (q.id >> 2)) % (int)Tp->mdl.size();
    q.sc = Tp->sc * (t == 'w' ? .94f + ((q.id * 37) % 11) / 100.f : 1.f);
    q.al = true; q.calm = false;
    q.pcd = 2 + R01() * 2; q.vcd = 3;
    if ((t == 'w' && R01() < .25f) || t == 's') q.scr = t == 's' ? 1.3f : .7f;  // alguns gritam ao ser acordados
    z_.push_back(std::move(q));
}

void ZombieSystem::Update(float dt, const CarSystem* cars) {
    if (!loaded_ || !enabled) return;
    dt = std::min(dt, 0.1f);
    if (!client_) Tick(dt, cars);
    else {  // cliente: suaviza as posições recebidas do host
        const float k2 = 1.f - std::exp(-dt * 14.f);
        for (Zombie& z : z_) {
            if (!z.hasNet) continue;
            if (std::hypot(z.nx - z.x, z.nz - z.z) > 6.f) { z.x = z.nx; z.z = z.nz; }
            else { z.x += (z.nx - z.x) * k2; z.z += (z.nz - z.z) * k2; }
            z.tyaw = z.nyaw; z.hy = z.nyaw;
        }
    }
    for (auto it = feed.begin(); it != feed.end();) { it->t -= dt; it = it->t <= 0 ? feed.erase(it) : it + 1; }
    if (bileT_ > 0) bileT_ -= dt;
    shake = shake > .02f ? shake * std::exp(-dt * 3.5f) : 0.f;
    VomStep(dt);
    // animação (zAnim): suaviza giro, mede velocidade, escolhe e avança clipes
    const float k = 1.f - std::exp(-dt * 12.f);
    for (Zombie& z : z_) {
        const ZType* Tp = &types_[0];
        for (auto& t : types_) if (t.c == z.t) Tp = &t;
        int st = z.d ? (z.rx.Dying() ? (z.hit == 11 ? 11 : 4) : 9) : z.st;  // morrendo: ainda de pé, reagindo, antes do clipe de morte
        z.yaw += AngDiff(z.yaw, z.tyaw) * k;
        float sp = std::hypot(z.x - z.px, z.z - z.pz) / std::max(dt, .001f);
        z.px = z.x; z.pz = z.z;
        z.sm += (sp - z.sm) * std::min(1.f, dt * 8.f);
        if (st != z.ls) {
            z.ls = st;
            if (st == 3) z.sa++;
            ZPick p = Pick(z, st, *Tp); Play(z, p); z.lastClip = p.name;
        } else if (st == 3 && z.cur.clip >= 0 && z.cur.once && z.cur.done) {
            z.sa++;
            ZPick p = Pick(z, 3, *Tp); z.cur.clip = -1; Play(z, p); z.lastClip = p.name;
        } else if (st == 1 || st == 2 || st == 6) {
            ZPick p = Pick(z, st, *Tp); Play(z, p); z.lastClip = p.name;
        }
        Advance(z, dt);
        if (st == 12 && z.head.y != 0) { z.vt += dt; if (z.vt > .16f) VomEmit(z, dt); } else z.vt = 0;
    }
}

void ZombieSystem::Tick(float dt, const CarSystem* cars) {
    pathBudget_ = 2;
    bool haveT = false;
    for (const Target& t : tg_) if (!t.dead) haveT = true;
    int alive = AliveCount();
    if (haveT && toSpawn_ <= 0 && alive == 0) {
        if (wave > 0 && !clr_) clr_ = true;  // (suprimentos lançados: virão com o airdrop)
        wvT_ -= dt;
        if (wvT_ <= 0) StartWave();
    }
    if (haveT && toSpawn_ > 0) { while (toSpawn_ > 0) { SpawnZ(); toSpawn_--; } }
    alive = AliveCount();
    left = alive + (int)std::max(0.f, toSpawn_);
    cd = (toSpawn_ <= 0 && alive == 0) ? (int)std::ceil(std::max(0.f, wvT_)) : 0;

    for (size_t zi = 0; zi < z_.size(); zi++) {
        Zombie& z = z_[zi];
        z.rx.Update(dt);
        if (z.d) {
            if (z.rx.Dying()) {  // ainda cambaleando antes de cair: anda um pouco na direção do tiro
                float nx2 = z.x + z.rx.pose().vel.x * dt, nz2 = z.z + z.rx.pose().vel.z * dt;
                if (!nav_.Blocked(nx2, nz2)) { z.x = nx2; z.z = nz2; }
            } else z.dt += dt;  // o tempo da morte (e do "fingir de morto") conta a partir da queda
            z.st = 9;
            if (z.fk && z.dt > 2.6f) { z.d = false; z.fk = false; z.rise = 1.7f; z.al = true; z.st = 10; z.rx.Reset(); }
            continue;
        }
        if (z.rage > 0) z.rage -= dt;
        const ZType* Tp = &types_[0];
        for (auto& t : types_) if (t.c == z.t) Tp = &t;
        const ZType& T = *Tp;
        if (!haveT) { z.st = 0; continue; }
        int bi = -1;
        float bdist = 1e9f;
        for (size_t ti = 0; ti < tg_.size(); ti++) {
            if (tg_[ti].dead) continue;
            float dd = std::hypot(tg_[ti].x - z.x, tg_[ti].z - z.z);
            if (dd < bdist) { bdist = dd; bi = (int)ti; }
        }
        if (bi < 0) { z.st = 0; continue; }
        const float bx = tg_[bi].x, bz = tg_[bi].z;
        curTid_ = tg_[bi].id;
        const bool bile = curTid_ == 0 && bileT_ > 0;
        float dx = bx - z.x, dz = bz - z.z, d = std::hypot(dx, dz);
        if (d < 1e-4f) d = 1e-4f;
        const float ux = dx / d, uz = dz / d, faceT = std::atan2(-dx, -dz);
        float want = z.hy, rate = 7, spd = 0, mx = 0, mz = 0;
        int st = 0;
        bool hasMv = false;
        // ---------- percepção ----------
        if (!z.al) {
            z.alT -= dt;
            if (z.alD >= 0) { z.alD -= dt; if (z.alD < 0) { z.alD = -1; ZAlert(z); } }
            z.lt -= dt;
            if (z.lt <= 0) {
                z.lt = .25f + R01() * .1f;
                z.sn = d < T.sight && (d < 5 || std::fabs(AngDiff(z.hy, faceT)) < T.fov) &&
                       Los3(z.x, z.z, bx, bz, map_->HeightAt(z.x, z.z) + 1.5f, map_->HeightAt(bx, bz) + 1.4f);
            }
            if (z.sn || (z.calm && z.alT <= 0) || (bile && d < 60)) ZAlert(z);
        }
        if (z.stg > 0) z.stg -= dt;
        if (z.rise > 0) { z.rise -= dt; st = 10; spd = 0; }
        else if (z.vom > 0) { z.vom -= dt; st = 12; spd = 0; want = faceT; rate = 9; }
        else if (z.scr > 0 && z.al) { z.scr -= dt; st = 7; want = faceT; rate = 9; }
        else if (z.stg > 0) { st = z.hit; spd = z.hitDir == 1 ? 1.2f : (z.hitDir == 0 ? -2.2f : -0.8f); want = z.hy; }  // costas: cambaleia para a frente
        else if (!z.al) {
            // ---------- ocioso / vagando ----------
            z.wT -= dt;
            if (z.wT <= 0) {
                z.wT = 3 + R01() * 5;
                if (R01() < .45f) { z.wx = 0; z.wz = 0; }
                else { float wa = R01() * 6.283f; z.wx = std::sin(wa); z.wz = std::cos(wa); }
            }
            if (z.wx != 0 || z.wz != 0) {
                if (nav_.Blocked(z.x + z.wx * 1.4f, z.z + z.wz * 1.4f)) z.wT = 0;
                want = std::atan2(-z.wx, -z.wz); rate = 2; spd = T.wsp; st = 1; mx = z.wx; mz = z.wz; hasMv = true;
                if (std::fabs(AngDiff(z.hy, want)) > .7f) { spd = 0; st = 0; }
            } else { st = 0; want = z.hy + std::sin(z.wT * .7f + z.id) * .15f; rate = 1; }
        } else {
            // ---------- caçando ----------
            float sp0 = T.sp * 1.06f * (1 + std::min(wave, 12) * .008f) * (z.rage > 0 ? 1.25f : 1.f);
            if (z.t == 'b' && z.hp < T.hp * (1 + wave * .1f) * .5f) sp0 *= 1.2f;  // tank enfurecido
            want = faceT; rate = z.t == 'b' ? 5.f : 9.f;
            const float rng = z.t == 'b' ? 2.7f : (z.t == 'r' ? 1.85f : (z.t == 'c' ? 1.5f : 1.75f));
            if (z.atk > 0) {  // golpe em andamento: dano no fim do wind-up
                z.atk -= dt; st = 3; spd = 0;
                if (z.atk <= 0) {
                    z.atk = 0;
                    z.cd = T.cd * .85f * (.85f + R01() * .3f);
                    if (d < rng + .9f && !ZWall(z.x, z.z, bx, bz)) {
                        float dm = T.dm * 1.15f * (1 + wave * .035f);
                        if (z.t == 'b') { ZHurt(dm, ux * 2.6f, uz * 2.6f); shake = std::max(shake, .7f); }
                        else ZHurt(dm, 0, 0);
                    }
                }
            } else if (z.t == 'r' && z.hasPj) {  // hunter no ar
                z.pjT += dt;
                float u = std::min(1.f, z.pjT / z.pjDur);
                z.x = z.pjSx + (z.pjEx - z.pjSx) * u; z.z = z.pjSz + (z.pjEz - z.pjSz) * u;
                st = 5; hasMv = false; spd = 0;
                want = std::atan2(-(z.pjEx - z.pjSx), -(z.pjEz - z.pjSz)); rate = 20;
                if (u >= 1) {
                    z.hasPj = false; z.pcd = 5 + R01() * 2.5f; z.cd = .15f;
                    if (d < 1.9f) ZHurt(T.dm * 1.2f, 0, 0);
                }
            } else {
                z.pcd -= dt; z.vcd -= dt; z.cd -= dt;
                z.lt -= dt;
                if (z.lt <= 0) { z.lt = .25f + R01() * .1f; z.sn = Los3(z.x, z.z, bx, bz, map_->HeightAt(z.x, z.z) + 1.2f, map_->HeightAt(bx, bz) + 1.2f); }
                bool wlB = d < rng + .3f && ZWall(z.x, z.z, bx, bz);
                if (z.t == 'r' && d > 3.5f && d < 11 && z.pcd <= 0 && z.sn && nav_.Los(z.x, z.z, bx, bz)) {  // salto (pounce)
                    z.hasPj = true; z.pjT = 0; z.pjDur = .5f + d * .04f; z.pjSx = z.x; z.pjSz = z.z; z.pjEx = bx - ux * .8f; z.pjEz = bz - uz * .8f; st = 5;
                } else if (z.t == 'x' && d < 8.5f && z.vcd <= 0 && z.sn) {  // boomer vomita: cega e chama a horda
                    z.vcd = 9; z.atk = 0; z.scr = 0; z.vom = .9f; st = 12; spd = 0;
                    Bile(curTid_, 6.5f);
                    ZNoise(bx, bz, 70);
                    for (auto& o : z_) if (!o.d && std::hypot(o.x - bx, o.z - bz) < 45) { o.al = true; o.calm = false; }
                    AddFeed("Boomer vomitou! A horda esta vindo!");
                } else if (d < rng && z.cd <= 0 && z.t != 'x' && !wlB) { z.atk = T.wu; st = 3; spd = 0; }
                else if (d < rng && z.t == 'x' && z.cd <= 0 && !wlB) { z.atk = T.wu; st = 3; spd = 0; z.cd = 1.2f; }
                else if (d > .9f || wlB) {
                    spd = sp0; st = 2;
                    if (z.t == 'r' && d > 14) { spd = sp0 * .55f; st = 6; }  // hunter espreita agachado antes de saltar
                    XZ tg2 = NavWp(z, bx, bz, dt);
                    float sx = tg2.x - z.x, sz = tg2.z - z.z, sl = std::hypot(sx, sz);
                    if (sl < 1e-4f) sl = 1;
                    mx = sx / sl; mz = sz / sl; hasMv = true; want = std::atan2(-mx, -mz);
                } else st = 3;
                if (z.t == 'x' && z.cd > 0 && d < rng) st = 3;
                if (z.sideT > 0 && !hasMv && spd > 0) {
                    z.sideT -= dt;
                    float cs = std::cos(1.2f * z.side), sn = std::sin(1.2f * z.side);
                    mx = ux * cs - uz * sn; mz = ux * sn + uz * cs; hasMv = true;
                }
            }
        }
        // ---------- movimento ----------
        float dh = AngDiff(z.hy, want);
        z.hy += std::max(-rate * dt, std::min(rate * dt, dh));
        if (!z.hasPj) {
            if (z.pvx != 0 || z.pvz != 0) {
                z.x += z.pvx * dt; z.z += z.pvz * dt;
                float pdc = std::exp(-dt * 6.5f);
                z.pvx *= pdc; z.pvz *= pdc;
                if (std::fabs(z.pvx) + std::fabs(z.pvz) < .08f) z.pvx = z.pvz = 0;
            }
            if (spd != 0) {
                float vx, vz;
                if (spd < 0) { vx = std::sin(z.hy) * (-spd); vz = std::cos(z.hy) * (-spd); }
                else if (hasMv) { vx = mx * spd; vz = mz * spd; }
                else { vx = ux * spd; vz = uz * spd; }
                z.x += vx * dt; z.z += vz * dt;
            }
            for (size_t oj = 0; oj < z_.size(); oj++) {
                Zombie& o2 = z_[oj];
                if (&o2 == &z || o2.d) continue;
                float ox = z.x - o2.x, oz = z.z - o2.z, od = std::hypot(ox, oz), rr = (z.t == 'b' || o2.t == 'b') ? 1.1f : .7f;
                if (od < rr && od > .001f) { z.x += ox / od * (rr - od) * .5f; z.z += oz / od * (rr - od) * .5f; }
            }
            nav_.PushOut(z.x, z.z, z.t == 'b' ? .7f : .5f);
            if (cars) {
                for (int c = 0; c < cars->Count(); c++) {
                    const Car& car = cars->At(c);
                    float bd = cars->BoxDistance(car, z.x, z.z);
                    if (bd < .5f) {  // empurra para fora da lataria
                        float ax = z.x - car.x, az = z.z - car.z, al = std::hypot(ax, az);
                        if (al > 1e-4f) { z.x += ax / al * (.5f - bd); z.z += az / al * (.5f - bd); }
                    }
                }
            }
        }
        map_->ClampToBounds(z.x, z.z);
        if (z.al && !z.hasPj) {
            z.stk += dt;
            if (z.stk > 1) {
                if (std::hypot(z.x - z.stx, z.z - z.stz) < .6f && d > 2) { z.side = R01() < .5f ? -1 : 1; z.sideT = 1.4f; }
                z.stx = z.x; z.stz = z.z; z.stk = 0;
            }
        }
        z.st = st; z.tyaw = z.hy;
    }
    curTid_ = 0;
    // remove os mortos antigos
    z_.erase(std::remove_if(z_.begin(), z_.end(), [](const Zombie& z) { return z.d && !z.fk && z.dt > 3.5f; }), z_.end());
}

// ---------- vômito do boomer ----------
void ZombieSystem::VomEmit(Zombie& z, float dt) {
    float fx = -std::sin(z.yaw), fz = -std::cos(z.yaw), sc = z.sc;
    V3 h{z.head.x + fx * .2f * sc, z.head.y + .02f * sc, z.head.z + fz * .2f * sc};
    z.vacc += dt * 75;
    int n = (int)z.vacc;
    z.vacc -= n;
    for (int i = 0; i < n && vomP_.size() < 150; i++) {
        float sp = 6 + R01() * 4, sd = (R01() - .5f) * .45f, ca = std::cos(sd), sa = std::sin(sd);
        float L = .5f + R01() * .35f, sz = (.14f + R01() * .18f) * sc;
        vomP_.push_back({h, {(fx * ca - fz * sa) * sp, .4f + R01() * 1.4f, (fx * sa + fz * ca) * sp}, L, L, sz, i % 3});
    }
}

void ZombieSystem::VomStep(float dt) {
    for (int i = (int)vomP_.size() - 1; i >= 0; i--) {
        VomP& p = vomP_[i];
        p.l -= dt; p.v.y -= 8 * dt;
        p.p.x += p.v.x * dt; p.p.y += p.v.y * dt; p.p.z += p.v.z * dt;
        float gy = map_->HeightAt(p.p.x, p.p.z);
        if (p.l <= 0 || p.p.y < gy + .05f) {
            if (p.p.y < gy + .1f && R01() < .3f) {
                if (vomS_.size() >= 26) vomS_.erase(vomS_.begin());
                float s2 = .35f + R01() * .45f;
                vomS_.push_back({{p.p.x, gy, p.p.z}, 7.f, 7.f, s2});
            }
            vomP_.erase(vomP_.begin() + i);
        }
    }
    for (int i = (int)vomS_.size() - 1; i >= 0; i--) {
        vomS_[i].l -= dt;
        if (vomS_[i].l <= 0) vomS_.erase(vomS_.begin() + i);
    }
    for (int i = (int)puffs_.size() - 1; i >= 0; i--) {
        Puff& p = puffs_[i];
        p.l -= dt; p.v.y -= 9 * dt;
        p.p.x += p.v.x * dt; p.p.y += p.v.y * dt; p.p.z += p.v.z * dt;
        if (p.l <= 0) puffs_.erase(puffs_.begin() + i);
    }
}

// ---------------------------------------------------------------- rede ----------------------------------------------------------------
void ZombieSystem::SetRemoteTargets(const std::vector<Target>& r) {
    if (tg_.empty()) tg_.push_back({});
    tg_.resize(1);
    for (const Target& t : r) tg_.push_back(t);
}

void ZombieSystem::SetShooter(int id) {
    curShooter_ = id;
    shx_ = tx_; shz_ = tz_;
    for (const Target& t : tg_) if (t.id == id) { shx_ = t.x; shz_ = t.z; }
}

bool ZombieSystem::DamageById(int id, float dmg, bool head, int shooterId) {
    for (auto& z : z_) {
        if (z.id != id || (z.d && !z.fk)) continue;
        SetShooter(shooterId);
        pts += 10;
        ZDamage(z, dmg, head);
        curShooter_ = 0;
        return true;
    }
    return false;
}

void ZombieSystem::ExportSnapshot(std::vector<Snap>& out) const {
    out.clear();
    for (const Zombie& z : z_) {
        Snap s;
        s.id = z.id; s.t = z.t; s.x = z.x; s.z = z.z; s.hy = z.hy; s.st = z.st; s.dk = z.dk;
        s.flags = (z.d ? 1 : 0) | (z.fk ? 2 : 0) | (z.boom ? 4 : 0);
        out.push_back(s);
    }
}

void ZombieSystem::ApplySnapshot(const std::vector<Snap>& snaps) {
    std::vector<Zombie> next;
    for (const Snap& s : snaps) {
        Zombie* z = nullptr;
        for (auto& q : z_) if (q.id == s.id) { z = &q; break; }
        Zombie nz;
        if (z) nz = *z;
        else {
            const ZType* Tp = &types_[0];
            for (auto& t : types_) if (t.c == s.t) Tp = &t;
            nz.id = s.id; nz.t = s.t;
            nz.model = (s.id * 7 + (s.id >> 2)) % (int)Tp->mdl.size();
            nz.sc = Tp->sc * (s.t == 'w' ? .94f + ((s.id * 37) % 11) / 100.f : 1.f);
            nz.x = nz.px = s.x; nz.z = nz.pz = s.z; nz.yaw = nz.tyaw = s.hy;
        }
        nz.nx = s.x; nz.nz = s.z; nz.nyaw = s.hy; nz.hasNet = true;
        nz.st = s.st; nz.dk = s.dk;
        bool wasD = nz.d;
        nz.d = (s.flags & 1) != 0; nz.fk = (s.flags & 2) != 0;
        if (nz.d && !wasD) nz.dt = 0;
        if ((s.flags & 4) && !nz.boom) {  // explosão do boomer: só o efeito visual
            nz.boom = true;
            float gy = map_->HeightAt(s.x, s.z) + .8f;
            for (int i = 0; i < 26; i++) {
                float a = R01() * 6.283f, sp = 2 + R01() * 6;
                puffs_.push_back({{s.x, gy, s.z}, {std::cos(a) * sp, R01() * 5, std::sin(a) * sp}, .6f, .6f, 0xe6e04a});
            }
            if (onBoom) onBoom();
        }
        next.push_back(std::move(nz));
    }
    z_ = std::move(next);
}
