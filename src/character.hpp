// Personagem CJ: esqueleto + animações + skinning por CPU (porte de CJ.make / drv do HTML original).
// Lê os arquivos de assets/player/ gerados por tools/extract_assets.py.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include <map>

#include "math3d.hpp"
#include "outfit.hpp"
#include "raylib.h"

class Character {
public:
    // Altura do modelo no espaço do esqueleto = 3,29; o jogo reduz para 1,8 m (SC = 1.8/3.29).
    static constexpr float kScale = 1.8f / 3.29f;

    // dir = esqueleto + clips (+ malhas, se meshDir vazio). meshDir = pasta de um modelo alternativo (ex.: assets/cop)
    // já pesado para o mesmo esqueleto; nesse modo não há corpo/roupas/tom de pele do CJ. Depois de InitWindow.
    bool Load(const std::string& dir, const std::string& meshDir = "");
    void Unload();

    int ClipIndex(const std::string& name) const;  // -1 se não existir
    float ClipDuration(int clip) const { return clips_[clip].dur; }
    int ClipCount() const { return (int)clips_.size(); }

    // Define a pose: peso e tempo (em segundos, já dentro de [0, dur]) de cada clip.
    // jumpW / dieW ajustam o quadril (tira o movimento de raiz, como o JS original).
    void SetPose(const std::vector<float>& weights, const std::vector<float>& times, float jumpW, float dieW);

    // Aplica skinning e desenha. yaw = direção do personagem (0 olha para -Z, como no JS).
    void Draw(const V3& pos, float yaw, float scaleMul = 1.0f);
    void SetTint(float r, float g, float b) { tint_[0] = r; tint_[1] = g; tint_[2] = b; }  // multiplica a cor (soldados/polícia)

    int NodeByName(const std::string& name) const;
    // posição de um osso no mundo, com a mesma transformação de Draw() (escala, giro em Y, posição)
    V3 NodeWorldPos(int node, const V3& pos, float yaw, float scaleMul = 1.0f) const;
    const M4& NodeWorld(int node) const { return world_[node]; }  // espaço do esqueleto (sem escala/rotação do modelo)

    // ---- roupas personalizadas (catálogo do HTML) ----
    bool LoadOutfits(const std::string& packPath);  // assets/pack/outfit.bin; false = sem catálogo (segue o corpo padrão)
    const OutfitDB& Outfits() const { return db_; }
    void Dress(const OutfitState& st);               // veste o personagem (pode demorar um pouco na primeira vez)

    // ---- cinemática inversa dos braços (porte de reach/aimB/rotW do JS) ----
    // Alvo e pólo em espaço do mundo do jogo. Chame depois de SetPose e antes de Draw.
    void ReachWorld(int upper, int fore, int hand, const V3& target, const V3& pole, const V3& pos, float yaw, float scaleMul);
    void RefreshSkin();  // recalcula as matrizes de skinning depois de mexer nos ossos

    // ---- ragdoll (Euphoria dos policiais) ----
    // Gira `bone` para que o segmento osso->filho aponte na direção `dirWorld` (espaço do mundo do jogo); frac mistura com a animação (0..1).
    void AimSegment(int bone, int child, const V3& dirWorld, float frac, float yaw);
    // Move o quadril para `targetWorld` (mundo do jogo); frac mistura com a posição da animação.
    void SetHipsWorld(const V3& targetWorld, const V3& pos, float yaw, float frac);

    // Torção do tronco + inclinação da mira (bloco "tronco" de drv() do JS): gira as 3 vértebras e a cabeça.
    // tw = torção em relação ao corpo (rad); lk = pitch de mira (rad, + = olhando para cima);
    // psi = direção do tronco no mundo (yaw + tw); yaw = yaw do corpo. Chame depois de SetPose e antes de ReachWorld.
    void TwistTorso(int spine0, int spine1, int spine2, int head, float tw, float lk, float psi, float yaw);

    // Reação a tiro (HR::Pose): dobra o tronco/pescoço. pitch > 0 = para a frente, roll > 0 = para a direita do tronco,
    // twist = giro (rad), hp/hr = pescoço. psi = direção do tronco, yaw = do corpo. Chame depois de SetPose/TwistTorso e antes dos braços.
    void ReactBend(int spine0, int spine1, int spine2, int head, float pitch, float roll, float twist, float headPitch, float headRoll, float psi, float yaw);

private:
    struct Node {
        int parent;
        V3 t;
        Q4 r;
        V3 s;
    };
    struct Track {
        int node;
        int kind;  // 0 = posição (3 floats/chave), 1 = quaternion (4 floats/chave)
        std::vector<float> times, vals;
    };
    struct Clip {
        std::string name;
        float dur = 0;
        std::vector<Track> tracks;
    };
    struct SkinMesh {
        Mesh mesh{};
        Material mat{};
        Texture2D tex{};
        int nv = 0, ni = 0;
        std::vector<float> pos, nor;
        std::vector<uint8_t> jnt;
        std::vector<float> wgt;
        std::vector<float> outP, outN;
        std::vector<unsigned char> outC;
        // --- partes do corpo / roupas ---
        int body = -1;               // 0 torso, 1 braços, 2 mãos, 3 cabeça, 4 sapatos, 5 pernas; -1 = peça de roupa
        bool visible = true;
        bool alphaTest = false;      // texturas recortadas (cabelo, chapéu...)
        bool ownsTex = false;        // a textura é só desta malha (senão é do cache/compartilhada)
        float col[3] = {221.f / 255.f, 221.f / 255.f, 221.f / 255.f};  // cor base (0xdddddd do JS nas texturas)
        std::vector<float> armw;     // mistura com a cor da pele por vértice (mangas curtas)
    };

    void ComputeWorld();
    void SplitBody();                       // separa torso / braços / mãos da malha 0 (splitBody do JS)
    void ClearExtras();
    void ApplyTone(int tone);
    Texture2D GetTex(const std::string& key, bool comp, const std::string& skinHex, const std::string& hairHex);
    SkinMesh MakeMesh(const std::vector<float>& pos, const std::vector<float>& nor, const std::vector<float>& uv,
                      const std::vector<uint8_t>& jnt, const std::vector<float>& wgt, const std::vector<uint16_t>& idx);
    void DrawOne(SkinMesh& sm, const V3& pos, float yaw, float scaleMul);
    void RotateBoneWorld(int node, const Q4& q);
    void AimBone(int bone, int child, const V3& to, float frac);
    V3 NodeModelPos(int node) const { return V3{world_[node].m[12], world_[node].m[13], world_[node].m[14]}; }

    std::vector<Node> nodes_;
    std::vector<std::string> names_;
    std::vector<int> joints_;
    std::vector<M4> ibm_;
    std::vector<M4> world_, jointM_;
    std::vector<Clip> clips_;
    std::vector<SkinMesh> meshes_;
    std::vector<V3> localT_;
    std::vector<Q4> localQ_;
    int hips_ = -1;
    float tint_[3] = {1.f, 1.f, 1.f};
    std::vector<SkinMesh> extras_;                // roupas vestidas
    OutfitDB db_;
    std::map<std::string, Texture2D> texCache_;   // texturas das roupas (PNG já decodificado)
    Texture2D whiteTex_{};
    Shader alphaShader_{};
    bool haveAlphaShader_ = false;
    Image bodyBase_{}, headBase_{};               // texturas originais (para o tom de pele)
    int tone_ = 1;
    float skinRgb_[3] = {0.72f, 0.55f, 0.39f};
    bool loaded_ = false;
};
