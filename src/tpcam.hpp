// Câmera em 3ª pessoa por cima do ombro direito — porte direto de tpPose() / stepPl() / MPX.cam() do Drill_Z.html.
//
// No HTML a câmera NÃO é uma órbita em volta do player: primeiro calcula-se o "olho" (altura de 1,7 m, abaixa ao agachar,
// dá um tranco ao pousar) com a rotação (yaw, pitch) do mouse, e a câmera de 3ª pessoa é o olho empurrado para trás
// (ao longo da direção do olhar) e para a direita/cima. Mirando ela chega mais perto e fecha o FOV; correndo recua e abre.
// A rotação da câmera continua sendo a do olho (por isso a mira, o centro da tela, fica sempre na frente do olho).
#pragma once
#include <algorithm>
#include <cmath>

#include "map_sf.hpp"
#include "math3d.hpp"

class TpCamera {
public:
    static constexpr float kBaseFov = 72.0f;  // ST.fov padrão do HTML

    struct In {
        V3 pos;                    // pés do player
        float yaw = 0, pitch = 0;  // rotação da câmera (pitch > 0 = olhando para cima, como no JS)
        float ads = 0;             // mira 0..1 (já suavizada)
        bool crouch = false, sprint = false, sniper = false;
        bool landed = false;       // acabou de pousar de uma queda forte (pv < -5 no JS) -> "tranco"
    };

    // Chame ao nascer / sair do carro / sempre que a câmera vier de outro modo (evita saltos).
    void Reset(const MapSF& map, const V3& pos, float fov) {
        gy_ = map.HeightAt(pos.x, pos.z);
        ch_ = landK_ = 0;
        fov_ = fov;
        ads_ = 0;
    }

    // Um passo por quadro, depois de atualizar o player.
    void Update(float dt, const In& in, const MapSF& map) {
        dt = std::min(0.1f, std::max(0.0001f, dt));
        const float ground = map.HeightAt(in.pos.x, in.pos.z);
        gy_ += (ground - gy_) * std::min(1.0f, dt * 18.0f);              // P.gy suavizado (não treme em rampas)
        const float py = std::max(0.0f, in.pos.y - ground);              // altura do pulo
        if (in.landed) landK_ = 0.12f;
        landK_ *= std::exp(-dt * 9.0f);
        ch_ += ((in.crouch ? 0.7f : 0.0f) - ch_) * std::min(1.0f, dt * 10.0f);
        ads_ = std::max(0.0f, std::min(1.0f, in.ads));

        // FOV: abre 5° correndo; mirando fecha 30% (sniper 72%)
        const float tf = (kBaseFov + (in.sprint ? 5.0f : 0.0f)) * (1.0f - ads_ * (in.sniper ? 0.72f : 0.3f));
        if (std::fabs(tf - fov_) > 0.02f) fov_ += (tf - fov_) * std::min(1.0f, dt * 12.0f);
        scoped_ = in.sniper && ads_ > 0.85f;

        // olho + direção do olhar (THREE: rotation(pitch, yaw, 0, 'YXZ'))
        eye_ = {in.pos.x, gy_ + 1.7f - ch_ + py - landK_, in.pos.z};
        const float cp = std::cos(in.pitch), sp = std::sin(in.pitch), sy = std::sin(in.yaw), cy = std::cos(in.yaw);
        fwd_ = {-cp * sy, sp, -cp * cy};

        // tpPose(): D = distância atrás do olho, S = ombro direito, U = altura extra
        const float D = 1.95f - 0.75f * ads_ + (in.sprint ? 0.4f : 0.0f), S = 0.66f + 0.2f * ads_, U = 0.26f - 0.1f * ads_;
        const float rx = cy, rz = -sy;  // "direita" da câmera
        const V3 c{eye_.x + rx * S - fwd_.x * D, eye_.y + U - fwd_.y * D, eye_.z + rz * S - fwd_.z * D};
        k_ = 1.0f;  // não deixa a câmera entrar no chão nem em prédios: recua até o último ponto livre (12 passos)
        for (int s = 1; s <= 12; s++) {
            const float f = s / 12.0f;
            const V3 p{eye_.x + (c.x - eye_.x) * f, eye_.y + (c.y - eye_.y) * f, eye_.z + (c.z - eye_.z) * f};
            if (p.y < map.HeightAt(p.x, p.z) + 0.3f || map.PointInBox(p.x, p.y, p.z)) { k_ = (s - 1) / 12.0f; break; }
        }
        if (scoped_) k_ = 0.0f;  // com a luneta do sniper a câmera volta para o olho (1ª pessoa)
        pos_ = {eye_.x + (c.x - eye_.x) * k_, eye_.y + (c.y - eye_.y) * k_, eye_.z + (c.z - eye_.z) * k_};
    }

    const V3& eye() const { return eye_; }      // olho (1ª pessoa)
    const V3& pos() const { return pos_; }      // posição da câmera de 3ª pessoa
    const V3& fwd() const { return fwd_; }      // direção do olhar (unitária)
    float fov() const { return fov_; }          // graus (vertical)
    bool scoped() const { return scoped_; }     // olhando pela luneta do sniper
    bool bodyVisible() const { return k_ > 0.25f; }  // câmera colada em parede/chão: o JS esconde o personagem
    // distância ao longo do olhar da câmera até o olho: o tiro/mira começa 0,4 m depois do olho (MPX.aim do JS)
    float aimStart() const {
        float t = (eye_.x - pos_.x) * fwd_.x + (eye_.y - pos_.y) * fwd_.y + (eye_.z - pos_.z) * fwd_.z;
        return std::max(0.0f, t) + 0.4f;
    }

private:
    V3 eye_{}, pos_{}, fwd_{0, 0, -1};
    float gy_ = 0, ch_ = 0, landK_ = 0, fov_ = kBaseFov, ads_ = 0, k_ = 1;
    bool scoped_ = false;
};
