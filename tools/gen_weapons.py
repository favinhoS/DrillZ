#!/usr/bin/env python3
"""
Gera src/weapon_data.inc a partir de reference_js/game_logic.js:
  - tabela WP (cadência, dano, balins, espalhamento, recuo, ponta do cano, corpo a corpo)
  - tabela AM (pente, reserva, tempo de recarga)
  - modelos procedurais das armas (chamadas bx()/cl() de mkG)

Uso: python3 tools/gen_weapons.py [reference_js/game_logic.js] [src/weapon_data.inc]
"""
import re
import sys

src = sys.argv[1] if len(sys.argv) > 1 else "reference_js/game_logic.js"
dst = sys.argv[2] if len(sys.argv) > 2 else "src/weapon_data.inc"
js = open(src, encoding="utf-8", errors="ignore").read()

# ---------- tabela WP ----------
m = re.search(r"var WP=\{(.*?)\n\};", js, flags=re.S)
assert m, "tabela WP nao encontrada"
wp_re = re.compile(r"(\w+):\{n:'([^']*)',s:'([^']*)',rate:([\d.]+),dmg:([\d.]+),pel:(\d+),spr:([\d.]+),"
                   r"rec:([\d.]+),mz:(-?[\d.]+)(?:,mel:1,rng:([\d.]+))?\}")
weapons = []
for k, n, s, rate, dmg, pel, spr, rec, mz, rng in wp_re.findall(m.group(1)):
    weapons.append(dict(k=k, n=n, s=s, rate=rate, dmg=dmg, pel=pel, spr=spr, rec=rec, mz=mz, mel=1 if rng else 0, rng=rng or "0"))
assert len(weapons) == 12, "esperava 12 armas, achei %d" % len(weapons)

# ---------- tabela AM ----------
m = re.search(r"var AM=\{(.*?)\};\n", js, flags=re.S)
am = {}
for k, mag, res, cur, rt in re.findall(r"(\w+):\{mag:(\d+),res:(\d+),cur:(\d+),rt:([\d.]+)\}", m.group(1)):
    am[k] = (mag, res, rt)
assert set(am) == {w["k"] for w in weapons}

# ---------- modelos (bx/cl entre a definicao de cl() e 'cur=akG;') ----------
start = js.index("function cl(r,l,m,x,y,z){var c=new THREE.Mesh(new THREE.CylinderGeometry(r,r,l,10)")
start = js.index("\n", start) + 1
end = js.index("cur=akG;", start)
region = re.sub(r"//[^\n]*", "", js[start:end])
mats = {"mM": 0, "mM2": 1, "mW": 2, "mW2": 3}
cur = "ak"
models = {}
tok = re.compile(r"mkG\('(\w+)'\)|\b(bx|cl)\(([^)]*)\)")
for mt in tok.finditer(region):
    if mt.group(1):
        cur = mt.group(1)
        continue
    kind, args = mt.group(2), [a.strip() for a in mt.group(3).split(",")]
    if kind == "bx":  # w,h,d,mat,x,y,z[,rx]
        w, h, d, mat, x, y, z = args[:7]
        rx = args[7] if len(args) > 7 else "0"
        models.setdefault(cur, []).append((0, w, h, d, mats[mat], x, y, z, rx))
    else:  # r,l,mat,x,y,z
        r, l, mat, x, y, z = args[:6]
        models.setdefault(cur, []).append((1, r, l, "0", mats[mat], x, y, z, "0"))
for w in weapons:
    assert w["k"] in models, "sem modelo para " + w["k"]


def f(v):
    s = repr(float(v))
    return s + "f"


out = ["// GERADO por tools/gen_weapons.py a partir de reference_js/game_logic.js - nao edite a mao.",
       "// Primitiva: cyl=0 caixa (a=largura, b=altura, c=profundidade) | cyl=1 cilindro ao longo de z (a=raio, b=comprimento)",
       "// mat: 0=0x33373d  1=0x4a4f57  2=0xa0622d  3=0x7a4a22",
       "struct WPrim { int cyl; float a, b, c; int mat; float x, y, z, rx; };", ""]
for w in weapons:
    out.append("static const WPrim kPrims_%s[] = {" % w["k"])
    for p in models[w["k"]]:
        out.append("    {%d, %s, %s, %s, %d, %s, %s, %s, %s}," % (p[0], f(p[1]), f(p[2]), f(p[3]), p[4], f(p[5]), f(p[6]), f(p[7]), f(p[8])))
    out.append("};")
out.append("")
out.append("struct WeaponDef {")
out.append("    const char* key; const char* name; const char* shortName;")
out.append("    float rate, dmg; int pellets; float spread, recoil, muzzleZ;")
out.append("    bool melee; float range; int mag, reserve; float reloadTime;")
out.append("    const WPrim* prims; int nprims;")
out.append("};")
out.append("static const WeaponDef kWeapons[] = {")
for w in weapons:
    mag, res, rt = am[w["k"]]
    out.append('    {"%s", "%s", "%s", %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, kPrims_%s, (int)(sizeof(kPrims_%s) / sizeof(WPrim))},' % (
        w["k"], w["n"], w["s"], f(w["rate"]), f(w["dmg"]), w["pel"], f(w["spr"]), f(w["rec"]), f(w["mz"]),
        "true" if w["mel"] else "false", f(w["rng"]), mag, res, f(rt), w["k"], w["k"]))
out.append("};")
out.append("static const int kNumWeapons = (int)(sizeof(kWeapons) / sizeof(WeaponDef));")
open(dst, "w").write("\n".join(out) + "\n")
print("OK:", len(weapons), "armas,", sum(len(v) for v in models.values()), "primitivas ->", dst)
