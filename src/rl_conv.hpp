// Conversão M4 (coluna-principal, igual ao three.js) -> Matrix do raylib.
// Os campos mK do raylib seguem o mesmo índice K = coluna*4 + linha.
#pragma once
#include "math3d.hpp"
#include "raylib.h"

inline Matrix ToRayMatrix(const M4& a) {
    Matrix r;
    r.m0 = a.m[0];   r.m1 = a.m[1];   r.m2 = a.m[2];   r.m3 = a.m[3];
    r.m4 = a.m[4];   r.m5 = a.m[5];   r.m6 = a.m[6];   r.m7 = a.m[7];
    r.m8 = a.m[8];   r.m9 = a.m[9];   r.m10 = a.m[10]; r.m11 = a.m[11];
    r.m12 = a.m[12]; r.m13 = a.m[13]; r.m14 = a.m[14]; r.m15 = a.m[15];
    return r;
}
