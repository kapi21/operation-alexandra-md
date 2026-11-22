"""Exporta la pantalla 18 del CPC a un PNG indexado 320x224 para SGDK (rescomp).
Uso (desde la raiz del repo):  python tools/build_map_md.py
Reutiliza el parser de build_map.py. Paleta: PALETA0 (H Data.asm) -> RGB hardware CPC.
"""
import os, sys
import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(__file__))
import build_map as bm
from gen_sprite_palette import CPC_HW

def decode_cpc_tile(t):
    """Mode 0 CPC estandar: byte = p0b0 p1b0 p0b2 p1b2 p0b1 p1b1 p0b3 p1b3 (bit7..0).
    Cada pixel CPC (4 por tile) se duplica en horizontal -> 8x8."""
    img = np.zeros((8, 8), dtype=np.uint8)
    for y in range(8):
        px = []
        for b in (t[y*2], t[y*2+1]):
            px.append(((b>>7)&1)|(((b>>3)&1)<<1)|(((b>>5)&1)<<2)|(((b>>1)&1)<<3))
            px.append(((b>>6)&1)|(((b>>2)&1)<<1)|(((b>>4)&1)<<2)|(((b>>0)&1)<<3))
        for i, p in enumerate(px):
            img[y, 2*i] = img[y, 2*i+1] = p
    # Los 8 pares de bytes del tile se guardan en orden de escritura del original (write_tile_screen_YX):
    # scanlines 1,2,4,3,7,5,6,8 (SET/RES de los bits 3,4,5 de H). Hay que recolocar las filas.
    return img[[0, 1, 3, 2, 5, 6, 4, 7]]

PALETA0 = [0x4f,0x54,0x44,0x55,0x5c,0x5d,0x56,0x4c,0x46,0x5e,0x40,0x5f,0x4e,0x47,0x4a,0x4b]  # TINTAS_JUEGO (H Bloques1KB.asm)
OUT = "ports/md/res/bg18.png"
Y_OFFSET_TILES = 2  # centra 24 filas en las 28 de MD

def md_level(v):  # 0/128/255 -> 0..7 -> 0/36/73.. RGB aprox MD (niveles de 3 bits)
    return {0: 0, 128: 4, 255: 7}[v] * 255 // 7

def cpc_indices(path=None, stiles=None):
    ts = []
    for p in (bm.TILESET0_PATH, bm.TILESET1_PATH):
        data = open(p, 'rb').read()
        ts.append([decode_cpc_tile(data[i*16:(i+1)*16]) for i in range(len(data)//16)])
    stiles = stiles or bm.parse_stiles(bm.STILES_PATH)
    grid = bm.parse_level(path or bm.PANTALLA18_PATH, stiles)

    img = np.zeros((224, 320), dtype=np.uint8)
    for y in range(24):
        for x in range(40):
            v = grid[y][x]
            if v == 0:
                continue
            tiles = ts[(v >> 8) & 1]
            idx = v & 0xFF
            if idx < len(tiles):
                yy = (y + Y_OFFSET_TILES) * 8
                img[yy:yy+8, x*8:x*8+8] = tiles[idx]

    return img

def main():
    img = cpc_indices()
    pal = []
    for i, ink in enumerate(PALETA0):
        if i == 0:  # pen 0 = transparente en el juego -> negro
            pal += [0, 0, 0]
            continue
        r, g, b = CPC_HW[ink]
        pal += [md_level(r), md_level(g), md_level(b)]
    im = Image.fromarray(img, 'P')
    im.putpalette(pal + [0]*(768-len(pal)))
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    im.save(OUT)
    print("escrito", OUT, "indices usados:", sorted(set(img.flatten().tolist())))

if __name__ == "__main__":
    main()
