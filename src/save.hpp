// Salvar/continuar (o HTML guarda no localStorage; aqui é um arquivo de texto simples ao lado do executável).
#pragma once
#include <string>
#include <vector>

struct SaveData {
    int mode = 0;  // 0 zumbis, 1 soldados
    float hp = 100, ar = 0, hm = 0, px = 0, pz = 0;
    int kits = 1, flares = 0, pts = 0, cash = 0, kills = 0, wave = 0;
    float dmgMul = 1.0f;
    struct W { std::string key; int cur = 0, res = 0; };
    std::vector<W> weapons;
    bool valid = false;
};

bool SaveGame(const std::string& path, const SaveData& d);
SaveData LoadGame(const std::string& path);

// Caminho do arquivo de save: ao lado do executável no PC; na pasta interna do app no Android.
std::string DefaultSavePath();
