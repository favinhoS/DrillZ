#include "audio.hpp"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <vector>

namespace {
constexpr int kRate = 22050;
uint32_t g_seed = 12345;
float Rnd() { g_seed = g_seed * 1664525u + 1013904223u; return (float)(g_seed >> 8) / 8388608.0f - 1.0f; }


template <class F>
Sound Gen(float dur, F f) {
    int n = (int)(dur * kRate);
    int16_t* d = (int16_t*)std::malloc(n * sizeof(int16_t));
    for (int i = 0; i < n; i++) {
        float t = (float)i / kRate, v = f(t, dur);
        v = std::fmax(-1.f, std::fmin(1.f, v));
        d[i] = (int16_t)(v * 30000);
    }
    Wave w{};
    w.frameCount = n; w.sampleRate = kRate; w.sampleSize = 16; w.channels = 1; w.data = d;
    Sound s = LoadSoundFromWave(w);
    UnloadWave(w);
    return s;
}
}  // namespace

void GameAudio::Init() {
    InitAudioDevice();
    ok_ = IsAudioDeviceReady();
    if (!ok_) return;
    float lp = 0;
    snd_[kShot] = Gen(.22f, [&](float t, float d) { lp += (Rnd() - lp) * .5f; return (lp * 1.4f + std::sin(t * 140 * 6.283f) * .6f) * std::exp(-t * 28) * (t < d ? 1.f : 0.f); });
    lp = 0;
    snd_[kEnemyShot] = Gen(.18f, [&](float t, float) { lp += (Rnd() - lp) * .35f; return lp * 1.2f * std::exp(-t * 30); });
    snd_[kHit] = Gen(.08f, [](float t, float) { return std::sin(t * 520 * 6.283f) * std::exp(-t * 60) * .8f; });
    snd_[kHurt] = Gen(.3f, [](float t, float) { return (std::sin(t * 120 * 6.283f) + std::sin(t * 77 * 6.283f)) * .45f * std::exp(-t * 9); });
    lp = 0;
    snd_[kBoom] = Gen(.9f, [&](float t, float) { lp += (Rnd() - lp) * .08f; return (lp * 2.6f + std::sin(t * 55 * 6.283f) * .7f) * std::exp(-t * 4.5f); });
    snd_[kPickup] = Gen(.18f, [](float t, float) { return std::sin(t * (t < .09f ? 660 : 880) * 6.283f) * .45f * std::exp(-t * 12); });
    snd_[kKill] = Gen(.25f, [](float t, float) { return std::sin(t * (300 - t * 500) * 6.283f) * .5f * std::exp(-t * 10); });
    lp = 0;
    snd_[kSwish] = Gen(.18f, [&](float t, float) { lp += (Rnd() - lp) * .15f; return lp * std::sin(t / .18f * 3.14159f) * 1.6f; });
}

void GameAudio::Unload() {
    if (!ok_) return;
    for (auto& s : snd_) if (s.frameCount > 0) UnloadSound(s);
    CloseAudioDevice();
    ok_ = false;
}

void GameAudio::Play(Snd s, float vol, float pitch) {
    if (!ok_ || snd_[s].frameCount == 0) return;
    SetSoundVolume(snd_[s], vol);
    SetSoundPitch(snd_[s], pitch);
    PlaySound(snd_[s]);
}
