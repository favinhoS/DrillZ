// GERADO por tools/gen_weapons.py a partir de reference_js/game_logic.js - nao edite a mao.
// Primitiva: cyl=0 caixa (a=largura, b=altura, c=profundidade) | cyl=1 cilindro ao longo de z (a=raio, b=comprimento)
// mat: 0=0x33373d  1=0x4a4f57  2=0xa0622d  3=0x7a4a22
struct WPrim { int cyl; float a, b, c; int mat; float x, y, z, rx; };

static const WPrim kPrims_ak[] = {
    {0, 0.06f, 0.085f, 0.3f, 0, 0.0f, 0.0f, 0.0f, 0.0f},
    {0, 0.055f, 0.02f, 0.28f, 1, 0.0f, 0.05f, -0.01f, 0.0f},
    {0, 0.05f, 0.09f, 0.22f, 2, 0.0f, -0.015f, 0.26f, 0.0f},
    {0, 0.052f, 0.11f, 0.02f, 0, 0.0f, -0.02f, 0.375f, 0.0f},
    {0, 0.04f, 0.11f, 0.05f, 3, 0.0f, -0.095f, 0.12f, -0.3f},
    {0, 0.01f, 0.02f, 0.07f, 0, 0.0f, -0.055f, 0.04f, 0.0f},
    {0, 0.058f, 0.055f, 0.22f, 2, 0.0f, -0.012f, -0.24f, 0.0f},
    {0, 0.05f, 0.03f, 0.2f, 2, 0.0f, 0.04f, -0.23f, 0.0f},
    {1, 0.012f, 0.3f, 0.0f, 0, 0.0f, 0.012f, -0.45f, 0.0f},
    {1, 0.014f, 0.2f, 0.0f, 1, 0.0f, 0.065f, -0.3f, 0.0f},
    {0, 0.02f, 0.05f, 0.02f, 0, 0.0f, 0.04f, -0.58f, 0.0f},
    {0, 0.016f, 0.04f, 0.016f, 0, 0.0f, 0.075f, -0.58f, 0.0f},
    {1, 0.018f, 0.05f, 0.0f, 0, 0.0f, 0.012f, -0.625f, 0.0f},
    {0, 0.036f, 0.09f, 0.06f, 1, 0.0f, -0.09f, -0.03f, 0.2f},
    {0, 0.036f, 0.09f, 0.06f, 1, 0.0f, -0.165f, -0.07f, 0.45f},
    {0, 0.03f, 0.015f, 0.03f, 0, 0.0f, 0.065f, 0.1f, 0.0f},
};
static const WPrim kPrims_pist[] = {
    {0, 0.04f, 0.045f, 0.22f, 1, 0.0f, 0.02f, -0.2f, 0.0f},
    {0, 0.036f, 0.03f, 0.18f, 0, 0.0f, -0.01f, -0.19f, 0.0f},
    {0, 0.034f, 0.1f, 0.05f, 3, 0.0f, -0.07f, -0.11f, -0.2f},
    {0, 0.01f, 0.02f, 0.05f, 0, 0.0f, -0.035f, -0.18f, 0.0f},
    {0, 0.012f, 0.015f, 0.012f, 0, 0.0f, 0.05f, -0.3f, 0.0f},
    {0, 0.02f, 0.012f, 0.012f, 0, 0.0f, 0.05f, -0.1f, 0.0f},
};
static const WPrim kPrims_smg[] = {
    {0, 0.055f, 0.08f, 0.3f, 0, 0.0f, 0.0f, -0.1f, 0.0f},
    {0, 0.05f, 0.02f, 0.28f, 1, 0.0f, 0.05f, -0.1f, 0.0f},
    {1, 0.012f, 0.2f, 0.0f, 0, 0.0f, 0.01f, -0.3f, 0.0f},
    {0, 0.04f, 0.1f, 0.05f, 3, 0.0f, -0.09f, 0.0f, -0.25f},
    {0, 0.03f, 0.03f, 0.2f, 1, 0.0f, 0.0f, 0.15f, 0.0f},
    {0, 0.032f, 0.14f, 0.05f, 1, 0.0f, -0.11f, -0.15f, 0.0f},
    {0, 0.012f, 0.03f, 0.012f, 0, 0.0f, 0.075f, -0.28f, 0.0f},
};
static const WPrim kPrims_shot[] = {
    {0, 0.055f, 0.075f, 0.32f, 0, 0.0f, 0.0f, -0.05f, 0.0f},
    {1, 0.02f, 0.55f, 0.0f, 0, 0.0f, 0.015f, -0.4f, 0.0f},
    {1, 0.016f, 0.45f, 0.0f, 1, 0.0f, -0.03f, -0.35f, 0.0f},
    {0, 0.05f, 0.045f, 0.16f, 2, 0.0f, -0.03f, -0.3f, 0.0f},
    {0, 0.05f, 0.09f, 0.28f, 2, 0.0f, -0.02f, 0.25f, 0.0f},
    {0, 0.04f, 0.09f, 0.05f, 3, 0.0f, -0.085f, 0.1f, -0.3f},
    {0, 0.01f, 0.02f, 0.01f, 0, 0.0f, 0.04f, -0.66f, 0.0f},
};
static const WPrim kPrims_snip[] = {
    {0, 0.05f, 0.075f, 0.35f, 0, 0.0f, 0.0f, -0.05f, 0.0f},
    {1, 0.014f, 0.55f, 0.0f, 0, 0.0f, 0.01f, -0.55f, 0.0f},
    {1, 0.02f, 0.05f, 0.0f, 1, 0.0f, 0.01f, -0.85f, 0.0f},
    {1, 0.03f, 0.25f, 0.0f, 1, 0.0f, 0.085f, -0.1f, 0.0f},
    {1, 0.036f, 0.03f, 0.0f, 0, 0.0f, 0.085f, -0.24f, 0.0f},
    {0, 0.015f, 0.03f, 0.03f, 0, 0.0f, 0.055f, -0.04f, 0.0f},
    {0, 0.015f, 0.03f, 0.03f, 0, 0.0f, 0.055f, -0.17f, 0.0f},
    {0, 0.05f, 0.1f, 0.3f, 2, 0.0f, -0.02f, 0.27f, 0.0f},
    {0, 0.035f, 0.07f, 0.06f, 1, 0.0f, -0.07f, -0.03f, 0.0f},
    {0, 0.04f, 0.09f, 0.05f, 3, 0.0f, -0.085f, 0.1f, -0.3f},
};
static const WPrim kPrims_lmg[] = {
    {0, 0.06f, 0.09f, 0.42f, 0, 0.0f, 0.0f, -0.15f, 0.0f},
    {0, 0.05f, 0.02f, 0.4f, 1, 0.0f, 0.055f, -0.15f, 0.0f},
    {1, 0.016f, 0.4f, 0.0f, 0, 0.0f, 0.01f, -0.55f, 0.0f},
    {0, 0.06f, 0.1f, 0.26f, 1, 0.0f, -0.09f, -0.05f, 0.0f},
    {0, 0.045f, 0.09f, 0.05f, 3, 0.0f, -0.09f, 0.05f, -0.25f},
    {0, 0.04f, 0.09f, 0.24f, 2, 0.0f, -0.01f, 0.28f, 0.0f},
};
static const WPrim kPrims_rev[] = {
    {0, 0.04f, 0.05f, 0.14f, 0, 0.0f, 0.01f, -0.05f, 0.0f},
    {1, 0.012f, 0.22f, 0.0f, 1, 0.0f, 0.025f, -0.2f, 0.0f},
    {1, 0.026f, 0.09f, 0.0f, 1, 0.0f, 0.0f, -0.04f, 0.0f},
    {0, 0.034f, 0.09f, 0.045f, 2, 0.0f, -0.07f, 0.01f, -0.3f},
};
static const WPrim kPrims_dmr[] = {
    {0, 0.05f, 0.07f, 0.4f, 0, 0.0f, 0.0f, -0.1f, 0.0f},
    {1, 0.014f, 0.5f, 0.0f, 1, 0.0f, 0.01f, -0.55f, 0.0f},
    {0, 0.04f, 0.09f, 0.3f, 2, 0.0f, -0.015f, 0.22f, 0.0f},
    {0, 0.03f, 0.1f, 0.04f, 3, 0.0f, -0.085f, 0.0f, -0.2f},
    {0, 0.03f, 0.04f, 0.16f, 1, 0.0f, 0.065f, -0.1f, 0.0f},
};
static const WPrim kPrims_knife[] = {
    {0, 0.015f, 0.05f, 0.28f, 1, 0.0f, 0.0f, -0.2f, 0.0f},
    {0, 0.028f, 0.03f, 0.11f, 2, 0.0f, 0.0f, -0.02f, 0.0f},
    {0, 0.05f, 0.02f, 0.02f, 0, 0.0f, 0.0f, -0.07f, 0.0f},
};
static const WPrim kPrims_bat[] = {
    {1, 0.03f, 0.75f, 0.0f, 2, 0.0f, 0.0f, -0.35f, 0.0f},
    {1, 0.048f, 0.32f, 0.0f, 2, 0.0f, 0.0f, -0.6f, 0.0f},
};
static const WPrim kPrims_sword[] = {
    {0, 0.022f, 0.07f, 0.72f, 1, 0.0f, 0.0f, -0.42f, 0.0f},
    {0, 0.2f, 0.025f, 0.035f, 0, 0.0f, 0.0f, -0.06f, 0.0f},
    {0, 0.03f, 0.03f, 0.16f, 3, 0.0f, 0.0f, 0.04f, 0.0f},
};
static const WPrim kPrims_pan[] = {
    {1, 0.13f, 0.03f, 0.0f, 0, 0.0f, 0.0f, -0.38f, 0.0f},
    {0, 0.03f, 0.03f, 0.3f, 3, 0.0f, 0.0f, -0.12f, 0.0f},
};

struct WeaponDef {
    const char* key; const char* name; const char* shortName;
    float rate, dmg; int pellets; float spread, recoil, muzzleZ;
    bool melee; float range; int mag, reserve; float reloadTime;
    const WPrim* prims; int nprims;
};
static const WeaponDef kWeapons[] = {
    {"ak", "AK-47", "AK", 0.1f, 1.0f, 1, 0.006f, 1.0f, -0.65f, false, 0.0f, 30, 90, 2.2f, kPrims_ak, (int)(sizeof(kPrims_ak) / sizeof(WPrim))},
    {"pist", "Pistola", "PST", 0.24f, 1.5f, 1, 0.004f, 0.7f, -0.33f, false, 0.0f, 15, 60, 1.5f, kPrims_pist, (int)(sizeof(kPrims_pist) / sizeof(WPrim))},
    {"smg", "Submetralhadora", "SMG", 0.06f, 0.7f, 1, 0.016f, 0.6f, -0.42f, false, 0.0f, 30, 90, 2.0f, kPrims_smg, (int)(sizeof(kPrims_smg) / sizeof(WPrim))},
    {"shot", "Escopeta", "ESC", 0.8f, 1.0f, 8, 0.12f, 3.0f, -0.7f, false, 0.0f, 8, 24, 2.8f, kPrims_shot, (int)(sizeof(kPrims_shot) / sizeof(WPrim))},
    {"snip", "Sniper", "SNP", 1.1f, 4.0f, 1, 0.0f, 4.0f, -0.88f, false, 0.0f, 5, 15, 3.2f, kPrims_snip, (int)(sizeof(kPrims_snip) / sizeof(WPrim))},
    {"lmg", "Metralhadora", "LMG", 0.075f, 1.1f, 1, 0.022f, 0.9f, -0.7f, false, 0.0f, 60, 180, 3.5f, kPrims_lmg, (int)(sizeof(kPrims_lmg) / sizeof(WPrim))},
    {"rev", "Revólver", "REV", 0.5f, 3.0f, 1, 0.003f, 2.2f, -0.36f, false, 0.0f, 6, 36, 2.2f, kPrims_rev, (int)(sizeof(kPrims_rev) / sizeof(WPrim))},
    {"dmr", "Fuzil DMR", "DMR", 0.35f, 2.4f, 1, 0.002f, 1.8f, -0.8f, false, 0.0f, 10, 40, 2.4f, kPrims_dmr, (int)(sizeof(kPrims_dmr) / sizeof(WPrim))},
    {"knife", "Faca", "FACA", 0.32f, 2.2f, 1, 0.0f, 0.0f, -0.3f, true, 1.7f, 0, 0, 1.0f, kPrims_knife, (int)(sizeof(kPrims_knife) / sizeof(WPrim))},
    {"bat", "Taco", "TACO", 0.62f, 3.2f, 1, 0.0f, 0.0f, -0.3f, true, 2.2f, 0, 0, 1.0f, kPrims_bat, (int)(sizeof(kPrims_bat) / sizeof(WPrim))},
    {"sword", "Espada", "ESPD", 0.5f, 4.5f, 1, 0.0f, 0.0f, -0.3f, true, 2.5f, 0, 0, 1.0f, kPrims_sword, (int)(sizeof(kPrims_sword) / sizeof(WPrim))},
    {"pan", "Panela", "PANL", 0.55f, 2.8f, 1, 0.0f, 0.0f, -0.3f, true, 1.9f, 0, 0, 1.0f, kPrims_pan, (int)(sizeof(kPrims_pan) / sizeof(WPrim))},
};
static const int kNumWeapons = (int)(sizeof(kWeapons) / sizeof(WeaponDef));
