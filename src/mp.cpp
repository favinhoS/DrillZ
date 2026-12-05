#include "mp.hpp"

#include <algorithm>
#include <cmath>

namespace {
float Sm(float a, float b, float x) { float t = std::max(0.f, std::min(1.f, (x - a) / (b - a))); return t * t * (3 - 2 * t); }
float Wrap(float t, float d) { if (d <= 0) return 0; t = std::fmod(t, d); return t < 0 ? t + d : t; }
constexpr float kSendDt = 1.0f / 15.0f;
}  // namespace

bool MpSystem::Load(const std::string& playerDir, const MapSF& map) {
    map_ = &map;
    if (!ch_.Load(playerDir)) return false;
    cIdle_ = ch_.ClipIndex("Idle"); cWalk_ = ch_.ClipIndex("Walking"); cRun_ = ch_.ClipIndex("Running");
    cCrI_ = ch_.ClipIndex("Crouch_Idle"); cCrW_ = ch_.ClipIndex("Crouched_W"); cDie_ = ch_.ClipIndex("Die");
    if (cIdle_ < 0 || cWalk_ < 0 || cRun_ < 0 || cCrI_ < 0 || cCrW_ < 0 || cDie_ < 0) return false;
    weights_.assign(ch_.ClipCount(), 0.f);
    times_.assign(ch_.ClipCount(), 0.f);
    loaded_ = true;
    return true;
}

void MpSystem::Unload() { Stop(); if (loaded_) ch_.Unload(); loaded_ = false; }

bool MpSystem::StartHost(int port, const std::string& name) {
    Stop();
    name_ = name;
    if (!server_.Listen(port)) { failed_ = true; return false; }
    role_ = kHost; myId_ = 0; nextId_ = 1; failed_ = false;
    return true;
}

bool MpSystem::StartJoin(const std::string& host, int port, const std::string& name) {
    Stop();
    name_ = name;
    if (!NetConn::Connect(host, port, conn_)) { failed_ = true; return false; }
    role_ = kClient; failed_ = false; welcomed_ = false;
    ByteWriter w;
    w.PutStr(name_);
    conn_.Send(kHello, w.b);
    conn_.Flush();
    return true;
}

void MpSystem::Stop() {
    server_.Close();
    conn_.Close();
    peers_.clear();
    remotes_.clear();
    role_ = kOff; welcomed_ = false;
}

int MpSystem::peers() const { return role_ == kHost ? (int)peers_.size() : (int)remotes_.size(); }

std::string MpSystem::status() const {
    if (role_ == kHost) return "HOST - " + std::to_string(peers_.size()) + " jogador(es) conectado(s)";
    if (role_ == kClient) return welcomed_ ? "CONECTADO ao host" : "conectando...";
    return failed_ ? "falha de rede" : "offline";
}

void MpSystem::WritePlayers(ByteWriter& w, const LocalState& me, int exceptId) const {
    std::vector<const Remote*> list;
    for (const auto& p : peers_) if (p->ready && p->id != exceptId) list.push_back(&p->r);
    w.Put<uint8_t>((uint8_t)(list.size() + (exceptId != 0 ? 1 : 0)));
    auto put = [&](int id, const std::string& nm, float x, float y, float z, float yaw, float sp, float hp, bool cr, bool dead) {
        w.Put<uint8_t>((uint8_t)id); w.PutStr(nm); w.Put(x); w.Put(y); w.Put(z); w.Put(yaw); w.Put(sp); w.Put(hp); w.Put<uint8_t>(cr); w.Put<uint8_t>(dead);
    };
    if (exceptId != 0) put(0, name_, me.x, me.y, me.z, me.yaw, me.speed, me.hp, me.crouch, me.dead);
    for (const Remote* r : list) put(r->id, r->name, r->nx, r->ny, r->nz, r->nyaw, r->speed, r->hp, r->crouch, r->dead);
}

void MpSystem::ReadPlayers(ByteReader& r) {
    int n = r.Get<uint8_t>();
    std::vector<Remote> next;
    for (int i = 0; i < n && r.ok; i++) {
        Remote q;
        q.id = r.Get<uint8_t>(); q.name = r.GetStr();
        q.nx = r.Get<float>(); q.ny = r.Get<float>(); q.nz = r.Get<float>(); q.nyaw = r.Get<float>();
        q.speed = r.Get<float>(); q.hp = r.Get<float>(); q.crouch = r.Get<uint8_t>() != 0; q.dead = r.Get<uint8_t>() != 0;
        if (q.id == myId_) continue;
        for (const auto& old : remotes_) if (old.id == q.id) { float nx = q.nx, ny = q.ny, nz = q.nz, nyaw = q.nyaw, sp = q.speed, hp = q.hp; bool cr = q.crouch, de = q.dead; std::string nm = q.name; q = old; q.nx = nx; q.ny = ny; q.nz = nz; q.nyaw = nyaw; q.speed = sp; q.hp = hp; q.crouch = cr; q.dead = de; q.name = nm; break; }
        next.push_back(q);
    }
    if (r.ok) remotes_ = std::move(next);
}

// ---------------------------------------------------------------- host ----------------------------------------------------------------
void MpSystem::HostUpdate(float dt, ZombieSystem& zs, const LocalState& me) {
    // novos jogadores
    NetConn nc;
    while (server_.Accept(nc)) {
        if ((int)peers_.size() >= kMaxClients) { ByteWriter w; nc.Send(kFull, w.b); nc.Flush(); nc.Close(); continue; }
        auto p = std::make_unique<Peer>();
        p->c = std::move(nc);
        p->id = nextId_++;
        peers_.push_back(std::move(p));
        nc = NetConn();
    }
    std::vector<ZombieSystem::Target> tgs;
    for (size_t i = 0; i < peers_.size();) {
        Peer& p = *peers_[i];
        bool alive = p.c.Pump();
        uint8_t type; std::vector<uint8_t> pl;
        while (alive && p.c.Pop(type, pl)) {
            ByteReader r(pl);
            if (type == kHello) {
                p.r.name = r.GetStr(); if (p.r.name.empty()) p.r.name = "Jogador" + std::to_string(p.id);
                p.r.id = p.id; p.ready = true;
                ByteWriter w; w.Put<uint8_t>((uint8_t)p.id); w.Put<uint8_t>(0);
                p.c.Send(kWelcome, w.b);
                if (onToast) onToast(p.r.name + " entrou no jogo");
            } else if (type == kPState && p.ready) {
                p.r.nx = r.Get<float>(); p.r.ny = r.Get<float>(); p.r.nz = r.Get<float>(); p.r.nyaw = r.Get<float>();
                p.r.speed = r.Get<float>(); p.r.hp = r.Get<float>(); p.r.crouch = r.Get<uint8_t>() != 0; p.r.dead = r.Get<uint8_t>() != 0;
                if (!p.r.init) { p.r.x = p.r.nx; p.r.y = p.r.ny; p.r.z = p.r.nz; p.r.yaw = p.r.nyaw; p.r.init = true; }
            } else if (type == kZHit && p.ready) {
                int id = r.Get<int32_t>(); float dmg = r.Get<float>(); bool head = r.Get<uint8_t>() != 0;
                if (r.ok && dmg > 0 && dmg < 400) zs.DamageById(id, dmg, head, p.id);
            } else if (type == kZPush && p.ready) {
                float x = r.Get<float>(), z = r.Get<float>(), yaw = r.Get<float>();
                if (r.ok) zs.PushAt(x, z, yaw);
            }
        }
        if (!alive || !p.c.Open()) {
            if (onToast && p.ready) onToast(p.r.name + " saiu");
            peers_.erase(peers_.begin() + i);
            continue;
        }
        if (p.ready) tgs.push_back({p.id, p.r.nx, p.r.nz, p.r.dead});
        i++;
    }
    zs.SetRemoteTargets(tgs);
    zs.onHurtRemote = [this](int id, float dm, float kx, float kz) {
        for (auto& p : peers_) if (p->id == id && p->ready) { ByteWriter w; w.Put(dm); w.Put(kx); w.Put(kz); p->c.Send(kHurt, w.b); }
    };
    zs.onBileRemote = [this](int id, float t) {
        for (auto& p : peers_) if (p->id == id && p->ready) { ByteWriter w; w.Put(t); p->c.Send(kBile, w.b); }
    };
    // quem desenhar: os clientes prontos (interpolados)
    remotes_.clear();
    const float k = 1.f - std::exp(-dt * 12.f);
    for (auto& p : peers_) {
        if (!p->ready) continue;
        Remote& r = p->r;
        r.x += (r.nx - r.x) * k; r.y += (r.ny - r.y) * k; r.z += (r.nz - r.z) * k;
        r.yaw += AngDiff(r.yaw, r.nyaw) * k;
        remotes_.push_back(r);
    }
    // snapshots a 15 Hz
    sendT_ -= dt;
    if (sendT_ <= 0) {
        sendT_ = kSendDt;
        std::vector<ZombieSystem::Snap> snap;
        zs.ExportSnapshot(snap);
        for (auto& p : peers_) {
            if (!p->ready) continue;
            ByteWriter w;
            WritePlayers(w, me, p->id);
            p->c.Send(kPlayers, w.b);
            ByteWriter z;
            z.Put<int16_t>((int16_t)zs.wave); z.Put<int16_t>((int16_t)zs.left); z.Put<int16_t>((int16_t)zs.cd); z.Put<int32_t>(zs.kills); z.Put<int32_t>(zs.pts);
            z.Put<uint8_t>((uint8_t)std::min<size_t>(zs.feed.size(), 4));
            for (size_t i = 0; i < zs.feed.size() && i < 4; i++) { z.PutStr(zs.feed[i].s); z.Put(zs.feed[i].t); }
            z.Put<uint16_t>((uint16_t)std::min<size_t>(snap.size(), 1500));
            for (size_t i = 0; i < snap.size() && i < 1500; i++) {
                const auto& s = snap[i];
                z.Put<int32_t>(s.id); z.Put<uint8_t>((uint8_t)s.t); z.Put(s.x); z.Put(s.z); z.Put(s.hy); z.Put<int8_t>((int8_t)s.st); z.Put<int8_t>((int8_t)s.dk); z.Put<uint8_t>(s.flags);
            }
            p->c.Send(kZombies, z.b);
        }
    }
    for (auto& p : peers_) p->c.Flush();
}

// ---------------------------------------------------------------- cliente ----------------------------------------------------------------
void MpSystem::ClientUpdate(float dt, ZombieSystem& zs, const LocalState& me) {
    if (!conn_.Open()) { if (role_ == kClient && welcomed_) { if (onToast) onToast("Desconectado do host"); } failed_ = true; Stop(); return; }
    bool alive = conn_.Pump();
    uint8_t type; std::vector<uint8_t> pl;
    while (alive && conn_.Pop(type, pl)) {
        ByteReader r(pl);
        if (type == kWelcome) { myId_ = r.Get<uint8_t>(); welcomed_ = true; zs.SetClientMode(true); if (onToast) onToast("Conectado! Voce e o jogador " + std::to_string(myId_)); }
        else if (type == kFull) { if (onToast) onToast("Sala cheia"); failed_ = true; Stop(); return; }
        else if (type == kPlayers) ReadPlayers(r);
        else if (type == kZombies) {
            zs.wave = r.Get<int16_t>(); zs.left = r.Get<int16_t>(); zs.cd = r.Get<int16_t>(); zs.kills = r.Get<int32_t>(); zs.pts = r.Get<int32_t>();
            int nf = r.Get<uint8_t>();
            std::vector<ZombieSystem::Feed> fd;
            for (int i = 0; i < nf && r.ok; i++) { ZombieSystem::Feed f; f.s = r.GetStr(); f.t = r.Get<float>(); fd.push_back(f); }
            int n = r.Get<uint16_t>();
            std::vector<ZombieSystem::Snap> snap;
            for (int i = 0; i < n && r.ok; i++) {
                ZombieSystem::Snap s;
                s.id = r.Get<int32_t>(); s.t = (char)r.Get<uint8_t>(); s.x = r.Get<float>(); s.z = r.Get<float>(); s.hy = r.Get<float>();
                s.st = r.Get<int8_t>(); s.dk = r.Get<int8_t>(); s.flags = r.Get<uint8_t>();
                snap.push_back(s);
            }
            if (r.ok) { zs.feed = fd; zs.ApplySnapshot(snap); }
        } else if (type == kHurt) { float dm = r.Get<float>(), kx = r.Get<float>(), kz = r.Get<float>(); if (r.ok && onHurt) onHurt(dm, kx, kz); }
        else if (type == kBile) { float t = r.Get<float>(); if (r.ok && onBile) onBile(t); }
    }
    if (!alive) { if (onToast) onToast("Conexao com o host caiu"); failed_ = true; Stop(); return; }
    if (!welcomed_) return;
    zs.onClientHit = [this](int id, float dmg, bool head) { ByteWriter w; w.Put<int32_t>(id); w.Put(dmg); w.Put<uint8_t>(head); conn_.Send(kZHit, w.b); };
    zs.onClientPush = [this](float x, float z, float yaw) { ByteWriter w; w.Put(x); w.Put(z); w.Put(yaw); conn_.Send(kZPush, w.b); };
    const float k = 1.f - std::exp(-dt * 12.f);
    for (auto& r : remotes_) {
        if (!r.init) { r.x = r.nx; r.y = r.ny; r.z = r.nz; r.yaw = r.nyaw; r.init = true; }
        r.x += (r.nx - r.x) * k; r.y += (r.ny - r.y) * k; r.z += (r.nz - r.z) * k; r.yaw += AngDiff(r.yaw, r.nyaw) * k;
    }
    sendT_ -= dt;
    if (sendT_ <= 0) {
        sendT_ = kSendDt;
        ByteWriter w;
        w.Put(me.x); w.Put(me.y); w.Put(me.z); w.Put(me.yaw); w.Put(me.speed); w.Put(me.hp); w.Put<uint8_t>(me.crouch); w.Put<uint8_t>(me.dead);
        conn_.Send(kPState, w.b);
    }
    conn_.Flush();
}

void MpSystem::Update(float dt, ZombieSystem& zs, const LocalState& me) {
    dt = std::min(dt, 0.1f);
    if (role_ == kHost) HostUpdate(dt, zs, me);
    else if (role_ == kClient) ClientUpdate(dt, zs, me);
}

// ---------------------------------------------------------------- desenho ----------------------------------------------------------------
void MpSystem::DrawOne(Remote& r) {
    const float dt = 1.f / 60.f;
    float gy = map_->HeightAt(r.x, r.z);
    float sp = r.speed;
    r.sm += (sp - r.sm) * .2f;
    float u = r.sm;
    r.cb += ((r.crouch ? 1.f : 0.f) - r.cb) * .15f;
    r.dw += ((r.dead ? 1.f : 0.f) - r.dw) * .13f;
    r.deadT = r.dead ? r.deadT + dt : 0.f;
    float wi = 1 - Sm(.2f, 1.f, u), wr = Sm(3.2f, 5.f, u), ww = Sm(.2f, 1.f, u) * (1 - wr), cw = Sm(.2f, 1.2f, u), gw = 1 - r.dw;
    std::fill(weights_.begin(), weights_.end(), 0.f);
    weights_[cIdle_] = wi * (1 - r.cb) * gw; weights_[cWalk_] = ww * (1 - r.cb) * gw; weights_[cRun_] = wr * (1 - r.cb) * gw;
    weights_[cCrI_] = (1 - cw) * r.cb * gw; weights_[cCrW_] = cw * r.cb * gw; weights_[cDie_] = r.dw;
    float tot = 0;
    for (float w : weights_) tot += w;
    if (tot < 1e-4f) { weights_[cIdle_] = 1; tot = 1; }
    for (float& w : weights_) w /= tot;
    r.tIdle = Wrap(r.tIdle + dt, ch_.ClipDuration(cIdle_));
    r.tCrI = Wrap(r.tCrI + dt, ch_.ClipDuration(cCrI_));
    r.tWalk = Wrap(r.tWalk + dt * std::min(1.9f, std::max(.6f, .55f + u * .4f)), ch_.ClipDuration(cWalk_));
    r.tRun = Wrap(r.tRun + dt * std::min(2.2f, std::max(.9f, .85f + .14f * u)), ch_.ClipDuration(cRun_));
    r.tCrW = Wrap(r.tCrW + dt * std::min(1.6f, std::max(.6f, .5f + u * .45f)), ch_.ClipDuration(cCrW_));
    times_[cIdle_] = r.tIdle; times_[cWalk_] = r.tWalk; times_[cRun_] = r.tRun; times_[cCrI_] = r.tCrI; times_[cCrW_] = r.tCrW;
    times_[cDie_] = std::min(r.deadT, ch_.ClipDuration(cDie_));
    ch_.SetPose(weights_, times_, 0.f, r.dw);
    ch_.SetTint(.45f, .75f, 1.f);  // aliados em azul
    ch_.Draw({r.x, gy, r.z}, r.yaw, 1.0f);
}

void MpSystem::Draw() {
    if (!loaded_ || role_ == kOff) return;
    if (role_ == kHost) { for (auto& p : peers_) if (p->ready && p->r.init) DrawOne(p->r); }  // o estado da animação fica no próprio peer
    else for (auto& r : remotes_) DrawOne(r);
}

void MpSystem::DrawLabels(const Camera3D& cam) const {
    if (role_ == kOff) return;
    for (const auto& r : remotes_) {
        Vector3 p{r.x, map_->HeightAt(r.x, r.z) + 2.15f, r.z};
        Vector3 fw{cam.target.x - cam.position.x, cam.target.y - cam.position.y, cam.target.z - cam.position.z};
        if ((p.x - cam.position.x) * fw.x + (p.y - cam.position.y) * fw.y + (p.z - cam.position.z) * fw.z <= 0) continue;
        Vector2 s = GetWorldToScreen(p, cam);
        std::string t = r.name + (r.dead ? " (caido)" : "");
        DrawText(t.c_str(), (int)s.x - MeasureText(t.c_str(), 16) / 2, (int)s.y, 16, Color{120, 200, 255, 255});
    }
}
