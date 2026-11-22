"""Fuente de colores para la pantalla de titulo (pantalla 0 del original) -> ports/md/src/title_data.c/.h
Imprime_Texto del original pinta cada glifo con un degradado LUT distinto (COLOR_VERDE 34, MORADO 35, ROJO1 36, ROJO2 37).
Aqui: 4 fuentes (A-Z, 0-9, ':') con su propia paleta de 16 colores (PAL2, que en el titulo no usa ningun sprite).
Uso (raiz): py -3.11 tools/export_md_title.py
"""
import os, sys
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(__file__))
import mdgfx
import export_md_hud as h

LUTS = (34, 35, 36, 37)                     # verde, morado, rojo1, rojo2
CHARS = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:.,!?'-/[]=" + h.EXTRA      # las letras extra (Ñ, acentos) son los codigos 96.. de los textos

def main():
    glyphs = {(l, c): h.glyph_rgb(c, l) for l in LUTS for c in CHARS}
    glyphs[('tri', '>')] = h.tile_rgb(64)                                   # triangulo de los menus (como en la pausa)
    px = np.concatenate([g.reshape(-1, 3) for g in glyphs.values()]).astype(np.float32)
    snapped = mdgfx.snap_md(px)
    uniq = np.unique(snapped, axis=0)
    uniq = np.array([u for u in uniq if tuple(u) != (0, 0, 0)])
    print("colores del titulo (sin negro):", len(uniq))
    if len(uniq) > 15:
        q = Image.fromarray(uniq.astype(np.uint8).reshape(-1, 1, 3), 'RGB').quantize(15, method=Image.Quantize.MEDIANCUT)
        uniq = mdgfx.snap_md(np.array(q.getpalette()[:45], np.float32).reshape(-1, 3))
    pal = np.vstack([[0, 0, 0], uniq]).astype(np.float32)
    pal = np.vstack([pal, np.zeros((16 - len(pal), 3), np.float32)])      # indices sin usar y 15 = negro
    tiles, index = [], {}
    def reg(t):
        s = mdgfx.snap_md(t.astype(np.float32))
        d = ((s[:, :, None, :] - pal[None, None]) ** 2).sum(-1).argmin(-1).astype(np.uint8)
        d[d == 0] = 15                  # negro opaco (indice 15, color 0 de la paleta): el texto lleva fondo negro como GAME OVER
        k = d.tobytes()
        if k not in index: index[k] = len(tiles); tiles.append(d)
        return index[k]
    tmap = {k: reg(g) for k, g in glyphs.items()}
    print("tiles del titulo:", len(tiles))
    def word(rgb):
        lv = [int(np.abs(mdgfx.MD_LEVELS - v).argmin()) for v in rgb]
        return (lv[2] << 9) | (lv[1] << 5) | (lv[0] << 1)
    with open("ports/md/src/title_data.h", "w") as f:
        f.write("#ifndef TITLE_DATA_H\n#define TITLE_DATA_H\n#include <genesis.h>\n"
                f"#define TITLE_NTILES {len(tiles)}\n#define TITLE_NCHARS {len(CHARS)}\n"
                "extern const u16 title_pal[16];\nextern const u32 title_tiles[][8];\n"
                "extern const u16 title_font[4][TITLE_NCHARS];   // [color: 0 verde, 1 morado, 2 rojo1, 3 rojo2][indice del caracter: title_cmap]\n"
                "extern const u8 title_cmap[128];                // codigo del texto -> indice en title_font (0xFF = no existe)\n"
                "extern const u16 title_tri;                      // tile del triangulo de los menus\n#endif\n")
    with open("ports/md/src/title_data.c", "w") as f:
        f.write('// Generado por tools/export_md_title.py\n#include "title_data.h"\n')
        f.write("const u16 title_pal[16] = {" + ",".join(f"0x{word(c):04X}" for c in pal) + "};\n")
        f.write("const u32 title_tiles[][8] = {\n")
        for t in tiles:
            f.write("  {" + ",".join("0x" + "".join(f"{v:X}" for v in row) for row in t) + "},\n")
        f.write("};\n")
        f.write("const u16 title_font[4][TITLE_NCHARS] = {\n")
        for l in LUTS:
            f.write("  {" + ",".join(str(tmap[(l, c)]) for c in CHARS) + "},\n")
        f.write("};\n")
        cmap = [0xFF] * 128
        for i, c in enumerate(CHARS): cmap[h.FONT_CODES.index(c) + 32] = i
        f.write("const u8 title_cmap[128] = {" + ",".join(map(str, cmap)) + "};\n")
        f.write(f"const u16 title_tri = {tmap[('tri', '>')]};\n")

if __name__ == "__main__":
    main()
