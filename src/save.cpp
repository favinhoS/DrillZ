#include "save.hpp"

#include <cstdio>
#if defined(PLATFORM_ANDROID)
#include <android_native_app_glue.h>
extern "C" struct android_app* GetAndroidApp(void);  // fornecido pelo raylib no Android
#endif
#include <fstream>
#include <sstream>

bool SaveGame(const std::string& path, const SaveData& d) {
    std::ofstream f(path, std::ios::trunc);
    if (!f) return false;
    f << "drillz_save 1\n";
    f << "mode " << d.mode << "\nhp " << d.hp << "\nar " << d.ar << "\nhm " << d.hm << "\npos " << d.px << " " << d.pz << "\n";
    f << "kits " << d.kits << "\nflares " << d.flares << "\npts " << d.pts << "\ncash " << d.cash << "\nkills " << d.kills << "\nwave " << d.wave << "\ndmg " << d.dmgMul << "\n";
    for (const auto& w : d.weapons) f << "w " << w.key << " " << w.cur << " " << w.res << "\n";
    return (bool)f;
}

SaveData LoadGame(const std::string& path) {
    SaveData d;
    std::ifstream f(path);
    if (!f) return d;
    std::string line;
    if (!std::getline(f, line) || line.rfind("drillz_save", 0) != 0) return d;
    while (std::getline(f, line)) {
        std::istringstream s(line);
        std::string k;
        s >> k;
        if (k == "mode") s >> d.mode; else if (k == "hp") s >> d.hp; else if (k == "ar") s >> d.ar; else if (k == "hm") s >> d.hm;
        else if (k == "pos") s >> d.px >> d.pz; else if (k == "kits") s >> d.kits; else if (k == "flares") s >> d.flares;
        else if (k == "pts") s >> d.pts; else if (k == "cash") s >> d.cash; else if (k == "kills") s >> d.kills; else if (k == "wave") s >> d.wave;
        else if (k == "dmg") s >> d.dmgMul;
        else if (k == "w") { SaveData::W w; s >> w.key >> w.cur >> w.res; if (!w.key.empty()) d.weapons.push_back(w); }
    }
    d.valid = d.hp > 0;
    return d;
}

std::string DefaultSavePath() {
#if defined(PLATFORM_ANDROID)
    struct android_app* app = GetAndroidApp();
    if (app && app->activity && app->activity->internalDataPath) return std::string(app->activity->internalDataPath) + "/drillz_save.txt";
#endif
    return "drillz_save.txt";
}
