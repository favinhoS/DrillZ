// Sons sintetizados (o HTML usa WebAudio; aqui geramos as ondas na carga, sem arquivos).
#pragma once
#include "raylib.h"

class GameAudio {
public:
    enum Snd { kShot, kEnemyShot, kHit, kHurt, kBoom, kPickup, kKill, kSwish, kCount };
    void Init();  // depois de InitWindow; se não houver dispositivo de áudio, tudo vira no-op
    void Unload();
    void Play(Snd s, float vol = 1.0f, float pitch = 1.0f);
    bool ok() const { return ok_; }

private:
    Sound snd_[kCount]{};
    bool ok_ = false;
};
