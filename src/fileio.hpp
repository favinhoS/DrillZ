#pragma once
#include <cstdint>
#include <cstring>
#include <sstream>
#include <string>
#include <vector>

#include "raylib.h"

#if defined(PLATFORM_ANDROID)
#include <android/asset_manager.h>
#include <android_native_app_glue.h>
extern "C" struct android_app* GetAndroidApp(void);
#endif

// No Android os assets ficam dentro do APK, onde FileExists() sempre falha.
inline bool AssetExists(const std::string& path) {
#if defined(PLATFORM_ANDROID)
    struct android_app* app = GetAndroidApp();
    if (app && app->activity && app->activity->assetManager) {
        AAsset* a = AAssetManager_open(app->activity->assetManager, path.c_str(), AASSET_MODE_UNKNOWN);
        if (a) { AAsset_close(a); return true; }
    }
    return false;
#else
    return FileExists(path.c_str());
#endif
}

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

template <class T>
inline T ReadAt(const std::vector<uint8_t>& v, size_t off) {
    T x{};
    if (off + sizeof(T) <= v.size()) std::memcpy(&x, v.data() + off, sizeof(T));
    return x;
}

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
