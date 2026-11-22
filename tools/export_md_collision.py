"""Mapa de durezas de la pantalla 18 -> ports/md/src/col18.c (40x28 tiles, alineado con el fondo MD).
Regla del original (H Constantes.asm): tile >= 137 solido, >= 132 mortal, resto vacio.
Salida: col18.c/.h y docs/preview_col18.png (superposicion). Uso: python tools/export_md_collision.py
"""
import os, sys
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(__file__))
import build_map as bm
import build_map_md as bmd

SOLID, KILL = 137, 132

def main():
    stiles = bm.parse_stiles(bm.STILES_PATH)
    grid = bm.parse_level(bm.PANTALLA18_PATH, stiles)
    col = np.zeros((28, 40), np.uint8)
    for y in range(24):
        for x in range(40):
            v = grid[y][x]
            if v == 0:
                continue
            t = v & 0xFF
            col[y + bmd.Y_OFFSET_TILES, x] = 1 if t >= SOLID else (2 if t >= KILL else 0)
    print("solidos:", int((col == 1).sum()), "mortales:", int((col == 2).sum()))
    with open("ports/md/src/col18.h", "w") as f:
        f.write("#ifndef COL18_H\n#define COL18_H\n#include <genesis.h>\n#define COL_COLS 40\n#define COL_ROWS 28\n"
                "#define COL_EMPTY 0\n#define COL_SOLID 1\n#define COL_KILL 2\nextern const u8 col18[COL_COLS*COL_ROWS];\n#endif\n")
    with open("ports/md/src/col18.c", "w") as f:
        f.write('// Generado por tools/export_md_collision.py\n#include "col18.h"\nconst u8 col18[] = {\n')
        for r in col:
            f.write(",".join(str(int(v)) for v in r) + ",\n")
        f.write("};\n")
    base = Image.open("docs/preview_bg18_md.png").convert("RGB") if os.path.exists("docs/preview_bg18_md.png") else Image.new("RGB", (320, 224))
    o = np.array(base).astype(np.float32)
    for r in range(28):
        for c in range(40):
            if col[r, c]:
                tint = np.array([255, 0, 0] if col[r, c] == 1 else [255, 255, 0], np.float32)
                o[r*8:r*8+8, c*8:c*8+8] = o[r*8:r*8+8, c*8:c*8+8] * 0.5 + tint * 0.5
    Image.fromarray(o.astype(np.uint8)).resize((640, 448), Image.NEAREST).save("docs/preview_col18.png")

if __name__ == "__main__":
    main()
