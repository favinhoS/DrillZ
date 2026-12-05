// Roupas personalizadas (porte do catálogo OFX/CJ.dress do HTML). Dados em assets/pack/outfit.bin
// (gerado por tools/make_outfit_pack.py). A montagem do personagem fica em Character::Dress (character.cpp).
#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace OutfitCfg {
constexpr int kSlots = 9;
inline const char* const kSlotName[kSlots] = {"hair", "mask", "hat", "glasses", "neck", "torso", "legs", "shoes", "watch"};
inline const char* const kSlotLabel[kSlots] = {"Cabelo", "Mascara", "Chapeu", "Oculos", "Colar", "Camisa", "Calca", "Sapato", "Relogio"};
inline const char* const kTones[5] = {"#4b2e1f", "#7a4b30", "#9a6a47", "#b98a63", "#d9a67e"};
inline const char* const kHair[7] = {"#17120f", "#4a2c17", "#8a5a2b", "#c9a65a", "#b3301f", "#e6e6e6", "#2c55a8"};
// paleta do botão COR (a primeira, vazia = cor original da peça)
inline const char* const kPalette[14] = {"", "#17181b", "#ececec", "#85888d", "#b3201f", "#2c55a8", "#2f6b3a",
                                         "#d8b629", "#e0742a", "#d96aa0", "#6b4428", "#a89868", "#5b6247", "#6b3f93"};
constexpr int kPaletteN = 14;
}  // namespace OutfitCfg

struct OutfitState {
    std::string st[OutfitCfg::kSlots];  // id do item por slot ("" = nada)
    std::string tn[OutfitCfg::kSlots];  // cor (#rrggbb) ou "" = original
    int sk = 1;                         // tom de pele 0..4
    int hc = 0;                         // cor do cabelo 0..6
    bool Any() const {
        for (int i = 0; i < OutfitCfg::kSlots; i++)
            if (!st[i].empty()) return true;
        return sk != 1 || hc != 0;
    }
};

struct OutfitItem {
    std::string slot, id, model, k, c, t;
};
struct OutfitModel {
    int nv = 0, ni = 0;
    float lo[3] = {0, 0, 0}, sc[3] = {1, 1, 1}, ulo[2] = {0, 0}, usc[2] = {1, 1};
    struct G { int mat = 0, n = 0, off = 0; };
    std::vector<G> groups;
    long p = 0, n = 0, u = 0, j = 0, w = 0, i = 0, a = -1;
    std::vector<std::string> mats;  // chave de textura por material (cabelos)
};
struct OutfitTex {
    bool alpha = false;
    size_t off = 0, len = 0;
};
struct OutfitPreset {
    std::string name, desc;
    OutfitState o;
};

class OutfitDB {
public:
    bool loaded = false;
    std::vector<OutfitItem> items;
    std::vector<int> bySlot[OutfitCfg::kSlots];  // índices em items
    std::map<std::string, OutfitModel> models;
    std::map<std::string, OutfitTex> texes;
    std::vector<OutfitPreset> presets;
    std::vector<uint8_t> blob;  // ofpack + PNGs

    bool Load(const std::string& path);
    const OutfitItem* Find(int slot, const std::string& id) const;
    OutfitState Random() const;
};

// salvar/carregar a escolha de roupas (arquivo de texto simples)
bool SaveOutfitState(const std::string& path, const OutfitState& s);
OutfitState LoadOutfitState(const std::string& path, const OutfitDB& db);
