#include "peoplenav.hpp"

#include <algorithm>
#include <cmath>
#include <queue>

void PeopleNav::Build(const MapSF& map) {
    map_ = &map;
    const int n = kN;
    const size_t N = size_t(n) * n;
    b_.assign(N, 0);
    g_.assign(N, 0.f);
    pr_.assign(N, 0);
    vis_.assign(N, 0);
    cl_.assign(N, 0);
    stamp_ = 0;

    walk_.clear();
    for (size_t i = 0; i < map.boxes.size(); i++) {
        const auto& k = map.boxes[i];
        if (k[4] < -50) continue;                                   // caixa "sem colisão" (nc)
        if (k[4] - map.HeightAt(k[0], k[1]) > 1.8f) continue;       // elevada (hi)
        walk_.push_back((int)i);
    }
    // grade espacial de 8 m para empurrar/consultar
    gcn_ = (int)std::ceil((-2 * kO) / kCell);
    grid_.assign(size_t(gcn_) * gcn_, {});
    for (int i : walk_) {
        const auto& k = map.boxes[i];
        int x0 = std::max(0, (int)std::floor((k[0] - k[2] - 1.5f - kO) / kCell)), x1 = std::min(gcn_ - 1, (int)std::floor((k[0] + k[2] + 1.5f - kO) / kCell));
        int z0 = std::max(0, (int)std::floor((k[1] - k[3] - 1.5f - kO) / kCell)), z1 = std::min(gcn_ - 1, (int)std::floor((k[1] + k[3] + 1.5f - kO) / kCell));
        for (int cz = z0; cz <= z1; cz++)
            for (int cx = x0; cx <= x1; cx++) grid_[size_t(cz) * gcn_ + cx].push_back(i);
    }

    for (int i : walk_) {
        const auto& k = map.boxes[i];
        int x0 = std::max(0, (int)std::floor((k[0] - k[2] - kR - kO) / kS)), x1 = std::min(n - 1, (int)std::floor((k[0] + k[2] + kR - kO) / kS));
        int z0 = std::max(0, (int)std::floor((k[1] - k[3] - kR - kO) / kS)), z1 = std::min(n - 1, (int)std::floor((k[1] + k[3] + kR - kO) / kS));
        for (int iz = z0; iz <= z1; iz++)
            for (int ix = x0; ix <= x1; ix++) {
                if (b_[size_t(iz) * n + ix]) continue;
                float x = kO + (ix + .5f) * kS, z = kO + (iz + .5f) * kS;
                float dx = std::max(std::fabs(x - k[0]) - k[2], 0.f), dz = std::max(std::fabs(z - k[1]) - k[3], 0.f);
                if (std::sqrt(dx * dx + dz * dz) < kR) b_[size_t(iz) * n + ix] = 1;
            }
    }
    for (int iz = 0; iz < n; iz++)
        for (int ix = 0; ix < n; ix++)
            if (!map.Inside(kO + (ix + .5f) * kS, kO + (iz + .5f) * kS)) b_[size_t(iz) * n + ix] = 1;

    // distância ao obstáculo (chanfro 2/3) -> células perto de parede custam mais
    d_.assign(N, 0);
    c_.assign(N, 0);
    for (size_t i = 0; i < N; i++) d_[i] = b_[i] ? 0 : 60;
    for (int iz = 0; iz < n; iz++)
        for (int ix = 0; ix < n; ix++) {
            size_t i = size_t(iz) * n + ix;
            if (!d_[i]) continue;
            int m = d_[i];
            if (ix > 0) m = std::min(m, d_[i - 1] + 2);
            if (iz > 0) m = std::min(m, d_[i - n] + 2);
            if (ix > 0 && iz > 0) m = std::min(m, d_[i - n - 1] + 3);
            if (ix < n - 1 && iz > 0) m = std::min(m, d_[i - n + 1] + 3);
            d_[i] = (uint8_t)m;
        }
    for (int iz = n - 1; iz >= 0; iz--)
        for (int ix = n - 1; ix >= 0; ix--) {
            size_t i = size_t(iz) * n + ix;
            if (!d_[i]) continue;
            int m = d_[i];
            if (ix < n - 1) m = std::min(m, d_[i + 1] + 2);
            if (iz < n - 1) m = std::min(m, d_[i + n] + 2);
            if (ix < n - 1 && iz < n - 1) m = std::min(m, d_[i + n + 1] + 3);
            if (ix > 0 && iz < n - 1) m = std::min(m, d_[i + n - 1] + 3);
            d_[i] = (uint8_t)m;
        }
    for (size_t i = 0; i < N; i++) c_[i] = (!b_[i] && d_[i] <= 3) ? 1 : 0;
}

int PeopleNav::C(float v) const { return std::max(0, std::min(kN - 1, (int)std::floor((v - kO) / kS))); }

bool PeopleNav::Blocked(float x, float z) const {
    int ix = (int)std::floor((x - kO) / kS), iz = (int)std::floor((z - kO) / kS);
    if (ix < 0 || iz < 0 || ix >= kN || iz >= kN) return true;
    return b_[size_t(iz) * kN + ix] != 0;
}

bool PeopleNav::Los(float ax, float az, float bx, float bz) const {
    float d = std::hypot(bx - ax, bz - az);
    if (d < 1.2f) return true;
    int n = (int)std::ceil(d / 0.25f);
    for (int i = 2; i <= n - 2; i++) {
        float u = (float)i / n;
        if (Blocked(ax + (bx - ax) * u, az + (bz - az) * u)) return false;
    }
    return true;
}

void PeopleNav::PushOut(float& x, float& z, float m) const {
    int cx = (int)std::floor((x - kO) / kCell), cz = (int)std::floor((z - kO) / kCell);
    if (cx < 0 || cz < 0 || cx >= gcn_ || cz >= gcn_) return;
    for (int i : grid_[size_t(cz) * gcn_ + cx]) {
        const auto& k = map_->boxes[i];
        float hx = k[2], hz = k[3];
        if (std::fabs(x - k[0]) > hx + m || std::fabs(z - k[1]) > hz + m) continue;
        float qx = std::max(k[0] - hx, std::min(x, k[0] + hx)), qz = std::max(k[1] - hz, std::min(z, k[1] + hz));
        float dx = x - qx, dz = z - qz, d2 = std::sqrt(dx * dx + dz * dz);
        if (d2 < m) {
            if (d2 > 1e-4f) { x = qx + dx / d2 * m; z = qz + dz / d2 * m; }
            else {
                float ex = hx - std::fabs(x - k[0]), ez = hz - std::fabs(z - k[1]);
                if (ex < ez) x = k[0] + (x >= k[0] ? 1 : -1) * (hx + m);
                else z = k[1] + (z >= k[1] ? 1 : -1) * (hz + m);
            }
        }
    }
}

bool PeopleNav::NearBox(float x, float z, float margin) const {
    int cx = (int)std::floor((x - kO) / kCell), cz = (int)std::floor((z - kO) / kCell);
    if (cx < 0 || cz < 0 || cx >= gcn_ || cz >= gcn_) return false;
    for (int i : grid_[size_t(cz) * gcn_ + cx]) {
        const auto& k = map_->boxes[i];
        float dx = std::max(std::fabs(x - k[0]) - k[2], 0.f), dz = std::max(std::fabs(z - k[1]) - k[3], 0.f);
        if (std::sqrt(dx * dx + dz * dz) < margin) return true;
    }
    return false;
}

bool PeopleNav::Path(float x0, float z0, float x1, float z1, std::vector<XZ>& out) {
    const int n = kN;
    auto nearest = [&](int ix, int iz, int& ox, int& oz) {
        if (!b_[size_t(iz) * n + ix]) { ox = ix; oz = iz; return true; }
        for (int r = 1; r < 16; r++)
            for (int dz = -r; dz <= r; dz++)
                for (int dx = -r; dx <= r; dx++) {
                    if (std::max(std::abs(dx), std::abs(dz)) != r) continue;
                    int a = ix + dx, b = iz + dz;
                    if (a < 0 || b < 0 || a >= n || b >= n) continue;
                    if (!b_[size_t(b) * n + a]) { ox = a; oz = b; return true; }
                }
        return false;
    };
    int sx, sz, gx, gz;
    if (!nearest(C(x0), C(z0), sx, sz) || !nearest(C(x1), C(z1), gx, gz)) return false;
    const int si = sz * n + sx, gi = gz * n + gx;
    const int st = ++stamp_;
    using QE = std::pair<float, int>;
    std::priority_queue<QE, std::vector<QE>, std::greater<QE>> pq;
    g_[si] = 0; vis_[si] = st; pr_[si] = -1;
    pq.push({0.f, si});
    int it = 0, bestI = si;
    float bestH = 1e9f;
    bool found = false;
    while (!pq.empty() && it++ < 9000) {
        int cur = pq.top().second;
        pq.pop();
        if (cl_[cur] == st) continue;
        cl_[cur] = st;
        int cx = cur % n, cz = cur / n;
        float h0 = std::hypot((float)(cx - gx), (float)(cz - gz));
        if (h0 < bestH) { bestH = h0; bestI = cur; }
        if (cur == gi) { found = true; break; }
        for (int dz = -1; dz <= 1; dz++)
            for (int dx = -1; dx <= 1; dx++) {
                if (!dx && !dz) continue;
                int a = cx + dx, b = cz + dz;
                if (a < 0 || b < 0 || a >= n || b >= n) continue;
                int ni = b * n + a;
                if (b_[ni] || cl_[ni] == st) continue;
                if (dx && dz && (b_[cz * n + a] || b_[b * n + cx])) continue;
                float ng = g_[cur] + (dx && dz ? 1.414f : 1.f) * (1.f + c_[ni] * 0.5f);
                if (vis_[ni] != st || ng < g_[ni]) {
                    vis_[ni] = st; g_[ni] = ng; pr_[ni] = cur;
                    pq.push({ng + std::hypot((float)(a - gx), (float)(b - gz)) * 1.1f, ni});
                }
            }
    }
    int endI = found ? gi : bestI;
    if (endI == si) return false;
    std::vector<XZ> pts;
    for (int c2 = endI; c2 >= 0; c2 = pr_[c2]) pts.push_back({kO + (c2 % n + .5f) * kS, kO + (c2 / n + .5f) * kS});
    std::reverse(pts.begin(), pts.end());
    pts[0] = {x0, z0};
    if (found && !Blocked(x1, z1)) pts.back() = {x1, z1};
    out.clear();
    out.push_back(pts[0]);
    size_t i0 = 0;
    while (i0 < pts.size() - 1) {
        size_t j = pts.size() - 1;
        while (j > i0 + 1 && !Los(pts[i0].x, pts[i0].z, pts[j].x, pts[j].z)) j--;
        out.push_back(pts[j]);
        i0 = j;
    }
    return true;
}
