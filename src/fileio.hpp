#pragma once
#include <cstdint>
#include <cstring>
#include <sstream>
#include <string>
#include <vector>

#include "raylib.h"

// Lê um arquivo inteiro (usa o carregador do raylib, que também funciona dentro do APK no Android).
inline std::vector<uint8_t> ReadAllBytes(const std::string& path) {
    int n = 0;
    unsigned char* d = LoadFileData(path.c_str(), &n);
    std::vector<uint8_t> v;
    if (d) {
        v.assign(d, d + n);
        UnloadFileData(d);
    }
    return v;
}

// Lê um valor em `off` sem problemas de alinhamento.
template <class T>
inline T ReadAt(const std::vector<uint8_t>& v, size_t off) {
    T x{};
    if (off + sizeof(T) <= v.size()) std::memcpy(&x, v.data() + off, sizeof(T));
    return x;
}

// Lê um arquivo de texto e devolve as linhas não vazias.
inline std::vector<std::string> ReadLines(const std::string& path) {
    std::vector<std::string> out;
    char* txt = LoadFileText(path.c_str());
    if (!txt) return out;
    std::istringstream in(txt);
    UnloadFileText(txt);
    std::string line;
    while (std::getline(in, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        if (!line.empty()) out.push_back(line);
    }
    return out;
}
