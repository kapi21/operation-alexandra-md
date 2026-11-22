"""Exporta a Alexandra (CPC) a una spritesheet PNG indexada para SGDK (rescomp).
Uso (desde la raiz del repo):  python tools/build_hero_md.py
Cada frame: 12 px CPC de ancho (duplicados -> 24 px) x 24 px (12 sup + 12 inf) = 3x3 tiles.
Hoja: 4 frames por fila (96x72). Paleta TINTAS_JUEGO, pen 0 transparente.
"""
import os, sys
import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(__file__))
from build_map_md import decode_cpc_tile  # noqa (solo para reusar bit-order)
from gen_sprite_palette import CPC_HW
from build_map_md import md_level, PALETA0

D = "operation-alexandra/project/Alexandre/"
OUT = "ports/md/res/hero.png"
WB, H = 6, 12  # bytes de ancho, alto de cada mitad

def decode(data):
    data = data + b'\x00' * (-len(data) % WB)
    n = len(data) // WB
    img = np.zeros((n, WB * 2), dtype=np.uint8)
    for i, b in enumerate(data):
        y, x = i // WB, (i % WB) * 2
        if OLD:
            img[y, x]   = ((b>>1)&1)+((b>>5)&1)*2+((b>>3)&1)*4+((b>>7)&1)*8
            img[y, x+1] = ((b>>0)&1)+((b>>4)&1)*2+((b>>2)&1)*4+((b>>6)&1)*8
        else:
            img[y, x]   = ((b>>7)&1)|(((b>>3)&1)<<1)|(((b>>5)&1)<<2)|(((b>>1)&1)<<3)
            img[y, x+1] = ((b>>6)&1)|(((b>>2)&1)<<1)|(((b>>4)&1)<<2)|(((b>>0)&1)<<3)
    return img

def render():
    top = decode(open(D + "hero-sup-izq.bin", "rb").read())
    bot = decode(open(D + "hero-inf-der.bin", "rb").read())
    n = min(len(top), len(bot)) // H
    print("frames:", n)
    sheet = np.zeros((3 * 24, 4 * 24), dtype=np.uint8)
    for f in range(n):
        t = top[f*H:(f+1)*H]
        if FLIP_TOP:
            t = np.fliplr(t)
        fr = np.vstack((t, bot[f*H:(f+1)*H]))   # 24 filas x 12 px
        fr = np.repeat(fr, 2, axis=1)           # 24 x 24
        r, c = divmod(f, 4)
        sheet[r*24:(r+1)*24, c*24:(c+1)*24] = fr
    import mdgfx
    idx = sheet[:, ::2]                                   # pixeles CPC (72 x 48)
    opaque = idx > 0
    cpc = [(0, 0, 0) if i == 0 else CPC_HW[k] for i, k in enumerate(PALETA0)]
    rgb = np.array(cpc, dtype=np.float32)[idx]
    rgb = mdgfx.edge_smooth(rgb, valid=opaque, sigma=SIGMA)
    rgb = mdgfx.snap_md(np.repeat(rgb, 2, axis=1))
    op = np.repeat(opaque, 2, axis=1)
    return rgb, op

def main():
    import build_sprites_md
    build_sprites_md.main()

SIGMA = 60.0
FLIP_TOP = True
OLD = False  # orden de bits estandar CPC Mode 0 (igual que el fondo)
if __name__ == "__main__":
    main()
