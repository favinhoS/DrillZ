#!/usr/bin/env python3
"""
Extrai todos os dados embutidos do Drill_Z.html para arquivos em assets/ e data/.

Uso:  python3 tools/extract_assets.py caminho/Drill_Z.html [pasta_saida]

Saída (pasta_saida, padrão = raiz do projeto):
  assets/zombies/meshes/zm_XX.json + .bin      malhas esqueletais dos zumbis
  assets/zombies/textures/<nome>.jpg           texturas dos zumbis
  assets/zombies/anims/<nome>.json + .bin      animações dos zumbis
  assets/map_sf/header.json                    cabeçalho do mapa (tiles, poi, tex...)
  assets/map_sf/<secao>.bin|.jpg|.png          seções do mapa (H, F, B, geo, texN...)
  assets/pack/ofpack.bin                       pacote binário de modelos (gunzip)
  data/outfit_db.json                          índice itens/texes/models/presets
  data/player_cj.json                          esqueleto/malhas/clips do player
  data/cars.json                               geometria dos carros
  reference_js/game_logic.js                   lógica do jogo (sem libs/dados) p/ portar
"""
import base64, gzip, json, os, re, struct, sys, zlib


def die(msg):
    print("ERRO:", msg)
    sys.exit(1)


def write(path, data, mode="wb"):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, mode) as f:
        f.write(data)


def split_len_json(raw):
    """Formato dos blocos zm/za/sfmap: uint32 LE (tamanho do JSON) + JSON + binário."""
    n = struct.unpack("<I", raw[:4])[0]
    header = json.loads(raw[4:4 + n].decode("utf-8"))
    return header, raw[4 + n:], n


def decompose(m):
    """Matriz 4x4 coluna-principal (three.js) -> (t[3], q[4] xyzw, s[3])."""
    import math
    c0, c1, c2 = m[0:3], m[4:7], m[8:11]
    sx = math.sqrt(sum(v * v for v in c0)) or 1.0
    sy = math.sqrt(sum(v * v for v in c1)) or 1.0
    sz = math.sqrt(sum(v * v for v in c2)) or 1.0
    r = [c0[0] / sx, c0[1] / sx, c0[2] / sx, c1[0] / sy, c1[1] / sy, c1[2] / sy, c2[0] / sz, c2[1] / sz, c2[2] / sz]
    # r = colunas; elementos m_ij (linha i, coluna j)
    m00, m10, m20 = r[0], r[1], r[2]
    m01, m11, m21 = r[3], r[4], r[5]
    m02, m12, m22 = r[6], r[7], r[8]
    tr = m00 + m11 + m22
    if tr > 0:
        s = math.sqrt(tr + 1.0) * 2
        q = [(m21 - m12) / s, (m02 - m20) / s, (m10 - m01) / s, 0.25 * s]
    elif m00 > m11 and m00 > m22:
        s = math.sqrt(1.0 + m00 - m11 - m22) * 2
        q = [0.25 * s, (m01 + m10) / s, (m02 + m20) / s, (m21 - m12) / s]
    elif m11 > m22:
        s = math.sqrt(1.0 + m11 - m00 - m22) * 2
        q = [(m01 + m10) / s, 0.25 * s, (m12 + m21) / s, (m02 - m20) / s]
    else:
        s = math.sqrt(1.0 + m22 - m00 - m11) * 2
        q = [(m02 + m20) / s, (m12 + m21) / s, 0.25 * s, (m10 - m01) / s]
    return [m[12], m[13], m[14]], q, [sx, sy, sz]


def export_player(d, out):
    """Exporta o player CJ: skeleton.bin/.txt, meshN.bin, texN.png, clips/*.bin, clips.txt, player.txt."""
    pdir = os.path.join(out, "assets/player")
    ab = base64.b64decode
    nodes = d["nodes"]
    sk = struct.pack("<ii", len(nodes), len(d["joints"]))
    names = []
    for n in nodes:
        if "m" in n:
            t, r, s = decompose(n["m"])
        else:
            t, r, s = n["t"], n["r"], n["s"]
        sk += struct.pack("<i3f4f3f", n["p"], *t, *r, *s)
        names.append(n["n"])
    sk += struct.pack("<%di" % len(d["joints"]), *d["joints"])
    ibm = ab(d["ibm"])
    assert len(ibm) == len(d["joints"]) * 64, "ibm com tamanho inesperado"
    sk += ibm
    write(os.path.join(pdir, "skeleton.bin"), sk)
    write(os.path.join(pdir, "skeleton.txt"), "\n".join(names) + "\n", "w")

    info = []
    for i, m in enumerate(d["meshes"]):
        pos, nor, uv, jnt, wgt, idx = (ab(m[k]) for k in ("pos", "nor", "uv", "jnt", "wgt", "idx"))
        nv, ni = len(pos) // 12, len(idx) // 2
        assert len(nor) == nv * 12 and len(uv) == nv * 8 and len(jnt) == nv * 4 and len(wgt) == nv * 16
        texidx = d["tex"][d["mats"][m["mat"]]]
        write(os.path.join(pdir, "mesh%d.bin" % i),
              struct.pack("<iii", nv, ni, texidx) + pos + nor + uv + jnt + wgt + idx)
        info.append("mesh %d %d %d" % (i, nv, ni))
    for i, im in enumerate(d["images"]):
        write(os.path.join(pdir, "tex%d.png" % i), ab(im))
    write(os.path.join(pdir, "player.txt"), "\n".join(["nmeshes %d" % len(d["meshes"]),
          "ntex %d" % len(d["images"]), "scale %r" % (1.8 / 3.29)] + info) + "\n", "w")

    cnames = []
    for name, c in d["clips"].items():
        b = struct.pack("<fi", c["dur"], len(c["tr"]))
        for t in c["tr"]:
            times, vals = ab(t["t"]), ab(t["v"])
            nk = len(times) // 4
            kind = 1 if t["p"] == "q" else 0
            assert len(vals) == nk * (4 if kind else 3) * 4, "valores com tamanho inesperado em " + name
            b += struct.pack("<iii", t["k"], kind, nk) + times + vals
        write(os.path.join(pdir, "clips", name + ".bin"), b)
        cnames.append(name)
    write(os.path.join(pdir, "clips.txt"), "\n".join(cnames) + "\n", "w")


def export_cars(d, out):
    """Exporta cada carro: assets/cars/<key>/part_<nome>.bin, tex.png e car.txt."""
    for key, c in d.items():
        cdir = os.path.join(out, "assets/cars", key)
        lines = ["bb " + " ".join(repr(v) for v in c["bb"]), "seat " + " ".join(repr(v) for v in c["seat"])]
        for w in c["wheels"]:
            lines.append("wheel %r %r %r %r" % (w["c"][0], w["c"][1], w["c"][2], w["r"]))
        for k in ("L", "R"):
            h = c["doors"][k]["hinge"]
            lines.append("door %s %r %r %r" % (k, h[0], h[1], h[2]))
        names = []
        for name, p in c["parts"].items():
            raw = base64.b64decode(p["b"])
            nv, ni = p["nv"], p["ni"]
            o = 0
            pos = struct.unpack_from("<%dh" % (nv * 3), raw, o); o += nv * 6
            nr = struct.unpack_from("<%db" % (nv * 3), raw, o); o += nv * 3 + ((nv * 3) % 2)
            uv = struct.unpack_from("<%dH" % (nv * 2), raw, o); o += nv * 4
            ix = raw[o:o + ni * 2]
            assert len(ix) == ni * 2, "indices incompletos em " + name
            blob = struct.pack("<ii", nv, ni)
            blob += struct.pack("<%df" % (nv * 3), *[v / 4000.0 for v in pos])
            blob += struct.pack("<%df" % (nv * 3), *[v / 127.0 for v in nr])
            blob += struct.pack("<%df" % (nv * 2), *[v / 65535.0 for v in uv])
            blob += ix
            write(os.path.join(cdir, "part_%s.bin" % name), blob)
            names.append(name)
        lines.append("parts " + " ".join(names))
        write(os.path.join(cdir, "car.txt"), "\n".join(lines) + "\n", "w")
        tex = c["tex"].split(",", 1)[1]
        write(os.path.join(cdir, "tex.png"), base64.b64decode(tex))


def main():
    if len(sys.argv) < 2:
        die(__doc__)
    src = sys.argv[1]
    out = sys.argv[2] if len(sys.argv) > 2 else os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    html = open(src, encoding="utf-8", errors="ignore").read()
    stats = {}

    # ---------- blocos <script type="text/plain" id="..."> ----------
    blocks = {}
    attrs = {}
    for m in re.finditer(r"<script([^>]*text/plain[^>]*)>(.*?)</script>", html, flags=re.S):
        a = m.group(1)
        i = re.search(r'id="([^"]+)"', a).group(1)
        blocks[i] = re.sub(r"\s+", "", m.group(2))
        attrs[i] = a

    # zumbis: malhas (zm), texturas (zt), animações (za)
    for i, b64 in blocks.items():
        raw = None
        if i.startswith("zm:"):
            raw = base64.b64decode(b64)
            header, binary, _ = split_len_json(raw)
            base = os.path.join(out, "assets/zombies/meshes", i.replace(":", "_"))
            write(base + ".json", json.dumps(header, indent=1), "w")
            write(base + ".bin", binary)
            stats["zm"] = stats.get("zm", 0) + 1
        elif i.startswith("zt:"):
            raw = base64.b64decode(b64)
            ext = "jpg" if raw[:3] == b"\xff\xd8\xff" else ("png" if raw[:4] == b"\x89PNG" else "bin")
            write(os.path.join(out, "assets/zombies/textures", i[3:] + "." + ext), raw)
            stats["zt"] = stats.get("zt", 0) + 1
        elif i.startswith("za:"):
            raw = base64.b64decode(b64)
            header, binary, _ = split_len_json(raw)
            base = os.path.join(out, "assets/zombies/anims", i[3:])
            write(base + ".json", json.dumps(header), "w")
            write(base + ".bin", binary)
            stats["za"] = stats.get("za", 0) + 1

    # ---------- ofpack (gzip) ----------
    if "ofpack" in blocks:
        write(os.path.join(out, "assets/pack/ofpack.bin"), gzip.decompress(base64.b64decode(blocks["ofpack"])))
        stats["ofpack"] = 1

    # ---------- sfmap (zlib) ----------
    if "sfmap" in blocks:
        raw = zlib.decompress(base64.b64decode(blocks["sfmap"]))
        M, _, ml = split_len_json(raw)
        mdir = os.path.join(out, "assets/map_sf")
        write(os.path.join(mdir, "header.json"), json.dumps(M, indent=1), "w")
        p = (4 + ml + 3) & ~3  # seções alinhadas em 4 bytes, como no JS original
        for name, size in M["secs"]:
            chunk = raw[p:p + size]
            ext = "bin"
            if name.startswith("tex"):
                ti = M["tex"].get(name[3:])
                ext = "png" if ti and ti[0] == "png" else "jpg"
            write(os.path.join(mdir, name + "." + ext), chunk)
            p += (size + 3) & ~3
        stats["map_sections"] = len(M["secs"])

        # tiles.bin: 10 campos de 4 bytes por tile -> ox,oz (float) + t,al,nv,ni,op,on,ou,oi (int32)
        tb = b"".join(struct.pack("<ffiiiiiiii", T["ox"], T["oz"], T["t"], T["al"], T["nv"], T["ni"],
                                  T["op"], T["on"], T["ou"], T["oi"]) for T in M["tiles"])
        write(os.path.join(mdir, "tiles.bin"), tb)
        # meta.txt: "chave valor valor ..." por linha (lido pelo C++ sem JSON)
        poi = M["poi"]
        ml_ = ["S %r" % M["S"], "HX0 %r" % M["HX0"], "HZ0 %r" % M["HZ0"], "HW %d" % M["HW"], "HH %d" % M["HH"],
               "nbox %d" % M["nbox"], "ntiles %d" % len(M["tiles"]),
               "house %r %r %r %r %r" % (poi["house"]["x"], poi["house"]["z"], poi["house"]["hx"],
                                          poi["house"]["hz"], poi["house"]["y"]),
               "shop %r %r" % (poi["shop"]["x"], poi["shop"]["z"]),
               "pcars %d %s" % (len(poi["pcars"]), " ".join("%r %r" % (a, b) for a, b in poi["pcars"])),
               "stn %d %s" % (len(poi["stn"]), " ".join("%r %r" % (a, b) for a, b in poi["stn"]))]
        write(os.path.join(mdir, "meta.txt"), "\n".join(ml_) + "\n", "w")

    # ---------- JSONs embutidos no código JS ----------
    scripts = [b for a, b in re.findall(r"<script([^>]*)>(.*?)</script>", html, flags=re.S)
               if "text/plain" not in a and "src=" not in a]
    js = "\n".join(scripts)
    lines = js.split("\n")
    keep = []
    dec = json.JSONDecoder()
    for ln in lines:
        s = ln.lstrip()
        if s.startswith('{"nodes":[') and "player_cj" not in stats:
            obj, _ = dec.raw_decode(s)
            write(os.path.join(out, "data/player_cj.json"), json.dumps(obj), "w")
            export_player(obj, out)
            stats["player_cj"] = 1
        elif s.startswith('{"items":[') and "outfit_db" not in stats:
            obj, _ = dec.raw_decode(s)
            write(os.path.join(out, "data/outfit_db.json"), json.dumps(obj), "w")
            stats["outfit_db"] = 1
        elif s.startswith("var CARD=") and "cars" not in stats:
            obj, _ = dec.raw_decode(s[len("var CARD="):])
            write(os.path.join(out, "data/cars.json"), json.dumps(obj), "w")
            export_cars(obj, out)
            stats["cars"] = 1
        else:
            keep.append(ln)
    write(os.path.join(out, "reference_js/game_logic.js"), "\n".join(keep), "w")
    stats["game_logic_lines"] = len(keep)

    print("Extraido:", json.dumps(stats))


if __name__ == "__main__":
    main()
