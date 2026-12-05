// Entrada unificada: teclado/mouse no PC, joystick virtual + botões na tela no celular.
#pragma once
#include "raylib.h"

struct InputState {
    float moveX = 0, moveY = 0;    // -1..1  (direita, frente), relativo à câmera
    float lookDX = 0, lookDY = 0;  // radianos neste quadro (câmera)
    bool jump = false;             // pressionou pular (evento)
    bool jumpHeld = false;         // segurando pular (freio de mão no carro)
    bool crouchToggle = false;     // alternar agachar (evento)
    bool action = false;           // entrar/sair do carro (evento)
    bool deadToggle = false;       // tecla de teste: animação de morte (evento)
    bool fireHeld = false;         // atirar (segurado)
    bool reload = false;           // recarregar (evento)
    bool adsHeld = false;          // mirar (segurado; no toque é um liga/desliga)
    bool sprintHeld = false;       // correr rápido (segurado; no toque é um liga/desliga)
    int weaponSlot = -1;           // trocar para o slot N (evento), -1 = nenhum
    int weaponStep = 0;            // +1 próxima / -1 anterior (evento)
    bool heal = false;             // usar kit médico (evento)
    bool shop = false;             // abrir loja (evento)
    bool throwFlare = false;       // jogar sinalizador (evento)
    bool push = false;             // empurrão (evento)
    bool giveAll = false;          // tecla de teste: todas as armas (evento)
};

class InputSystem {
public:
    explicit InputSystem(bool touchMode) : touch_(touchMode) { for (int& t : btnTouch_) t = -1; }
    void Poll(InputState& out);
    void DrawHud() const;  // joystick e botões (só no modo toque)
    bool TouchMode() const { return touch_; }

    enum Kind { kJump = 1, kCrouch, kAction, kFire, kReload, kNext, kSprint, kAds, kPush, kHeal, kShop, kThrow, kKinds };

private:
    struct Btn {
        Vector2 c;
        float r;
        int kind;
        const char* label;
    };
    int BuildButtons(Btn* out) const;
    float JoyRadius() const;

    bool touch_;
    int joyId_ = -1, lookId_ = -1;
    int btnTouch_[kKinds];
    Vector2 joyOrigin_{0, 0}, joyPos_{0, 0}, lastLook_{0, 0};
    bool sprintOn_ = false, adsOn_ = false;
};
