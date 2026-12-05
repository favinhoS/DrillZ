#include "input.hpp"

#include <algorithm>
#include <cmath>

namespace {
bool InBtn(Vector2 p, Vector2 c, float r) {
    float dx = p.x - c.x, dy = p.y - c.y;
    return dx * dx + dy * dy <= r * r;
}
}  // namespace

int InputSystem::BuildButtons(Btn* b) const {
    const float w = (float)GetScreenWidth(), h = (float)GetScreenHeight();
    const float R = std::min(w, h) * 0.085f;
    int n = 0;
    b[n++] = {{w - 1.7f * R, h - 1.7f * R}, R, kJump, "PULAR"};
    b[n++] = {{w - 1.7f * R, h - 1.7f * R - 2.4f * R}, 1.1f * R, kFire, "FOGO"};
    b[n++] = {{w - 1.7f * R - 2.3f * R, h - 1.7f * R}, 0.8f * R, kAction, "ENTRAR"};
    b[n++] = {{w - 1.7f * R - 2.3f * R, h - 1.7f * R - 1.9f * R}, 0.7f * R, kCrouch, "AGACHAR"};
    b[n++] = {{w - 1.2f * R - 3.2f * R, 1.3f * R}, 0.65f * R, kReload, "RECARR"};
    b[n++] = {{w - 1.2f * R, 1.3f * R}, 0.65f * R, kNext, "TROCAR"};
    b[n++] = {{w - 1.2f * R - 1.6f * R, 1.3f * R}, 0.65f * R, kAds, "MIRAR"};
    b[n++] = {{1.4f * R, h * 0.5f}, 0.7f * R, kSprint, "CORRER"};
    b[n++] = {{w - 1.7f * R - 4.4f * R, h - 1.7f * R}, 0.75f * R, kPush, "EMPURRAR"};
    b[n++] = {{w - 1.2f * R - 4.8f * R, 1.3f * R}, 0.65f * R, kHeal, "CURAR"};
    b[n++] = {{1.4f * R, h * 0.5f - 1.7f * R}, 0.65f * R, kShop, "LOJA"};
    b[n++] = {{1.4f * R, h * 0.5f + 1.7f * R}, 0.65f * R, kThrow, "JOGAR"};
    return n;
}

float InputSystem::JoyRadius() const { return std::min((float)GetScreenWidth(), (float)GetScreenHeight()) * 0.13f; }

void InputSystem::Poll(InputState& o) {
    o = InputState{};

    if (!touch_) {
        // ---------- teclado + mouse ----------
        float mx = (IsKeyDown(KEY_D) ? 1.f : 0.f) - (IsKeyDown(KEY_A) ? 1.f : 0.f);
        float my = (IsKeyDown(KEY_W) ? 1.f : 0.f) - (IsKeyDown(KEY_S) ? 1.f : 0.f);
        float len = std::sqrt(mx * mx + my * my);
        if (len > 1.f) { mx /= len; my /= len; }
        o.moveX = mx;
        o.moveY = my;
        Vector2 md = GetMouseDelta();
        o.lookDX = md.x * 0.0025f;
        o.lookDY = md.y * 0.0025f;
        o.jump = IsKeyPressed(KEY_SPACE);
        o.jumpHeld = IsKeyDown(KEY_SPACE);
        o.crouchToggle = IsKeyPressed(KEY_C) || IsKeyPressed(KEY_LEFT_CONTROL);
        o.action = IsKeyPressed(KEY_E);
        o.deadToggle = IsKeyPressed(KEY_K);
        o.fireHeld = IsMouseButtonDown(MOUSE_BUTTON_LEFT) || IsKeyDown(KEY_F);
        o.reload = IsKeyPressed(KEY_R);
        o.adsHeld = IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
        o.sprintHeld = IsKeyDown(KEY_LEFT_SHIFT);
        for (int k = 0; k < 9; k++)
            if (IsKeyPressed(KEY_ONE + k)) o.weaponSlot = k;
        float wh = GetMouseWheelMove();
        o.weaponStep = wh > 0.5f ? -1 : (wh < -0.5f ? 1 : 0);
        o.giveAll = IsKeyPressed(KEY_F5);
        o.push = IsKeyPressed(KEY_Q);
        o.heal = IsKeyPressed(KEY_H);
        o.shop = IsKeyPressed(KEY_B);
        o.throwFlare = IsKeyPressed(KEY_G);
        return;
    }

    // ---------- toque ----------
    const float w = (float)GetScreenWidth();
    Btn btns[kKinds];
    const int nb = BuildButtons(btns);
    const int n = GetTouchPointCount();

    // quais toques ainda existem
    bool alive[kKinds] = {false};
    bool seenJoy = false, seenLook = false;
    for (int i = 0; i < n; i++) {
        int id = GetTouchPointId(i);
        Vector2 p = GetTouchPosition(i);
        bool known = false;
        for (int k = 1; k < kKinds; k++)
            if (btnTouch_[k] == id) { alive[k] = true; known = true; }
        if (known) continue;
        if (id == joyId_) { seenJoy = true; joyPos_ = p; continue; }
        if (id == lookId_) {
            seenLook = true;
            o.lookDX += (p.x - lastLook_.x) * 0.006f;
            o.lookDY += (p.y - lastLook_.y) * 0.006f;
            lastLook_ = p;
            continue;
        }
        // toque novo: botão, joystick ou câmera
        bool onBtn = false;
        for (int b = 0; b < nb; b++) {
            if (!InBtn(p, btns[b].c, btns[b].r)) continue;
            int k = btns[b].kind;
            btnTouch_[k] = id;
            alive[k] = true;
            onBtn = true;
            if (k == kJump) o.jump = true;
            else if (k == kCrouch) o.crouchToggle = true;
            else if (k == kAction) o.action = true;
            else if (k == kReload) o.reload = true;
            else if (k == kNext) o.weaponStep = 1;
            else if (k == kSprint) sprintOn_ = !sprintOn_;
            else if (k == kAds) adsOn_ = !adsOn_;
            else if (k == kPush) o.push = true;
            else if (k == kHeal) o.heal = true;
            else if (k == kShop) o.shop = true;
            else if (k == kThrow) o.throwFlare = true;
            break;
        }
        if (onBtn) continue;
        if (p.x < w * 0.5f && joyId_ < 0) { joyId_ = id; joyOrigin_ = p; joyPos_ = p; seenJoy = true; }
        else if (lookId_ < 0) { lookId_ = id; lastLook_ = p; seenLook = true; }
    }
    for (int k = 1; k < kKinds; k++)
        if (!alive[k]) btnTouch_[k] = -1;
    if (!seenJoy) joyId_ = -1;
    if (!seenLook) lookId_ = -1;

    o.jumpHeld = btnTouch_[kJump] >= 0;
    o.fireHeld = btnTouch_[kFire] >= 0;
    o.sprintHeld = sprintOn_;
    o.adsHeld = adsOn_;

    if (joyId_ >= 0) {
        float R = JoyRadius();
        float dx = (joyPos_.x - joyOrigin_.x) / R, dy = (joyPos_.y - joyOrigin_.y) / R;
        float len = std::sqrt(dx * dx + dy * dy);
        if (len > 1.f) { dx /= len; dy /= len; len = 1.f; }
        if (len < 0.12f) { dx = dy = 0; }  // zona morta
        o.moveX = dx;
        o.moveY = -dy;
    }
}

void InputSystem::DrawHud() const {
    if (!touch_) return;
    Btn btns[kKinds];
    const int nb = BuildButtons(btns);
    for (int i = 0; i < nb; i++) {
        const Btn& b = btns[i];
        bool on = (b.kind == kSprint && sprintOn_) || (b.kind == kAds && adsOn_) || btnTouch_[b.kind] >= 0;
        DrawCircleV(b.c, b.r, Color{255, 255, 255, (unsigned char)(on ? 130 : 60)});
        DrawCircleLines((int)b.c.x, (int)b.c.y, b.r, Color{255, 255, 255, 200});
        int fs = b.r > 70 ? 16 : 12;
        DrawText(b.label, (int)(b.c.x - b.r * 0.7f), (int)(b.c.y - fs / 2), fs, WHITE);
    }
    if (joyId_ >= 0) {
        float R = JoyRadius();
        DrawCircleV(joyOrigin_, R, Color{255, 255, 255, 50});
        DrawCircleV(joyPos_, R * 0.4f, Color{255, 255, 255, 140});
    }
}
