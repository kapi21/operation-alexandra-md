"""Tabla de penumbra: color MD (9 bits) -> color MD oscurecido, segun TINTAS_JUEGO -> TINTAS_PENUMBRA del original.
Cada color se situa entre sus 2 tintas normales mas cercanas y se interpola entre sus equivalentes de penumbra.
Genera ports/md/src/light_data.c/.h.   Uso (raiz del repo): python tools/export_md_light.py
"""
import os, sys
import numpy as np
sys.path.insert(0, os.path.dirname(__file__))
import mdgfx
from gen_sprite_palette import CPC_HW

JUEGO = [0x4f, 0x54, 0x44, 0x55, 0x5c, 0x5d, 0x56, 0x4c, 0x46, 0x5e, 0x40, 0x5f, 0x4e, 0x47, 0x4a, 0x4b]   # TINTAS_JUEGO (H Bloques1KB.asm)
PENUM = [0x4f, 0x54, 0x54, 0x44, 0x5c, 0x58, 0x56, 0x5d, 0x56, 0x56, 0x46, 0x57, 0x5e, 0x5e, 0x4e, 0x53]   # TINTAS_PENUMBRA (H Data.asm)

DARKEN = 0.7      # factor extra sobre la tabla del original (mas penumbra): 1.0 = fiel a TINTAS_PENUMBRA

def main():
    src = np.array([CPC_HW[k] for k in JUEGO[1:]], np.float32)       # la tinta 0 es transparente: se ignora
    dst = np.array([CPC_HW[k] for k in PENUM[1:]], np.float32)
    lv = np.array(mdgfx.MD_LEVELS, np.float32)                       # 8 niveles de MD en 0..255
    out = []
    for idx in range(512):
        b, g, r = (idx >> 6) & 7, (idx >> 3) & 7, idx & 7
        c = np.array([lv[r], lv[g], lv[b]], np.float32)
        d = ((src - c) ** 2).sum(1)
        i, j = np.argsort(d)[:2]
        if d[i] < 1e-6: res = dst[i]
        else:
            wi, wj = 1 / d[i], 1 / d[j]
            res = (dst[i] * wi + dst[j] * wj) / (wi + wj)
        res = res * DARKEN
        lr, lg, lb = (int(np.abs(lv - v).argmin()) for v in res)
        out.append((lb << 9) | (lg << 5) | (lr << 1))
    with open("ports/md/src/light_data.h", "w") as f:
        f.write("#ifndef LIGHT_DATA_H\n#define LIGHT_DATA_H\n#include <genesis.h>\n"
                "// indice = (B<<6)|(G<<3)|R con niveles 0..7; valor = color MD oscurecido (penumbra del original)\n"
                "extern const u16 dark_lut[512];\n#endif\n")
    with open("ports/md/src/light_data.c", "w") as f:
        f.write('// Generado por tools/export_md_light.py\n#include "light_data.h"\nconst u16 dark_lut[512] = {\n')
        for k in range(0, 512, 16):
            f.write(",".join(f"0x{v:04X}" for v in out[k:k + 16]) + ",\n")
        f.write("};\n")
    print("ok: 512 entradas")

if __name__ == "__main__":
    main()
