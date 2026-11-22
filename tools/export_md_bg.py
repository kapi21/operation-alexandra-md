"""Pantalla 18 -> fondo Mega Drive de alta calidad (2 paletas por tile, suavizado de tramas).
Uso (raiz del repo):  python tools/export_md_bg.py
Salida: ports/md/src/bg18_data.c/.h  y  docs/preview_bg18_md.png
"""
import os, sys
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(__file__))
import build_map_md as bm
import mdgfx
from gen_sprite_palette import CPC_HW

SIGMA = 0.0     # fondos sin suavizar: pixel a pixel como el CPC (con 70 se perdian esvasticas y textos)
NPAL = 2

def kmeans(x, k, it=30):
    c = x[np.linspace(0, len(x) - 1, k).astype(int)].copy()
    for _ in range(it):
        lab = ((x[:, None, :] - c[None]) ** 2).sum(-1).argmin(1)
        for i in range(k):
            if (lab == i).any():
                c[i] = x[lab == i].mean(0)
    return lab

def md_word(rgb):
    lv = [int(np.abs(MD - v).argmin()) for v in rgb]
    return (lv[2] << 9) | (lv[1] << 5) | (lv[0] << 1)
MD = mdgfx.MD_LEVELS

def main():
    idx = bm.cpc_indices()[:, ::2]                       # 224 x 160 pixeles CPC
    pal = [(0, 0, 0) if i == 0 else CPC_HW[k] for i, k in enumerate(bm.PALETA0)]
    rgb = np.array(pal, dtype=np.float32)[idx]
    rgb = mdgfx.edge_smooth(rgb, sigma=SIGMA)
    rgb = mdgfx.snap_md(np.repeat(rgb, 2, axis=1))        # 224 x 320
    H, W = rgb.shape[:2]
    tiles = rgb.reshape(H // 8, 8, W // 8, 8, 3).transpose(0, 2, 1, 3, 4).reshape(-1, 8, 8, 3)

    # grupo de paleta por tile (k-means sobre color medio y varianza)
    feat = np.concatenate([tiles.mean((1, 2)), tiles.std((1, 2))], 1)
    lab = kmeans(feat, NPAL)
    pals, remap = [], np.zeros(tiles.shape[:3], np.uint8)
    for g in range(NPAL):
        px = tiles[lab == g].reshape(-1, 3)
        nz = px[(px.sum(1) > 0)]
        im = Image.fromarray(nz.astype(np.uint8).reshape(-1, 1, 3), 'RGB')
        q = im.quantize(colors=15, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
        p = np.array(q.getpalette()[:45], dtype=np.float32).reshape(-1, 3)
        p = mdgfx.snap_md(np.vstack([[0, 0, 0], p]))       # entrada 0 = negro
        pals.append(p)
        t = tiles[lab == g]
        d = ((t[:, :, :, None, :] - p[None, None, None]) ** 2).sum(-1)
        remap[lab == g] = d.argmin(-1)

    # tiles unicos (misma paleta + mismos indices)
    uniq, order, tmap = {}, [], []
    for i in range(len(tiles)):
        key = (int(lab[i]), remap[i].tobytes())
        if key not in uniq:
            uniq[key] = len(order); order.append(key)
        tmap.append((uniq[key], key[0]))
    print("tiles unicos:", len(order), "de", len(tiles))

    # vista previa
    out = np.zeros((H, W, 3), np.uint8)
    for i in range(len(tiles)):
        ty, tx = divmod(i, W // 8)
        out[ty*8:ty*8+8, tx*8:tx*8+8] = pals[lab[i]][remap[i]]
    os.makedirs("docs", exist_ok=True)
    Image.fromarray(out).save("docs/preview_bg18_md.png")

    # C
    src = "ports/md/src/"
    with open(src + "bg18_data.h", "w") as f:
        f.write("#ifndef BG18_DATA_H\n#define BG18_DATA_H\n#include <genesis.h>\n"
                f"#define BG18_NTILES {len(order)}\n#define BG18_COLS {W//8}\n#define BG18_ROWS {H//8}\n"
                "extern const u32 bg18_tiles[][8];\nextern const u16 bg18_map[];\n"
                "extern const u16 bg18_pal[2][16];\n#endif\n")
    with open(src + "bg18_data.c", "w") as f:
        f.write('// Generado por tools/export_md_bg.py\n#include "bg18_data.h"\n\n')
        f.write("const u16 bg18_pal[2][16] = {\n")
        for p in pals:
            f.write("    {" + ",".join(f"0x{md_word(c):04X}" for c in p) + "},\n")
        f.write("};\n\nconst u32 bg18_tiles[][8] = {\n")
        for key in order:
            r = np.frombuffer(key[1], np.uint8).reshape(8, 8)
            f.write("    {" + ",".join("0x" + "".join(f"{v:X}" for v in row) for row in r) + "},\n")
        f.write("};\n\nconst u16 bg18_map[] = {\n")
        for i, (t, g) in enumerate(tmap):
            f.write(f"0x{(g << 13) | t:04X},")
            if i % 40 == 39: f.write("\n")
        f.write("};\n")
    print("ok")

if __name__ == "__main__":
    main()
