"""Sprites de bala, babosa y explosion (CPC Mode 0) -> hojas PNG indexadas para SGDK con paleta compartida.
Uso (raiz): python tools/build_enemies_md.py   (salida: ports/md/res/{bala,babosa,explo}.png)
Todas comparten la misma paleta de 15 colores + transparente (se carga en PAL3).
"""
import os, sys
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(__file__))
import mdgfx
from gen_sprite_palette import CPC_HW
from build_map_md import PALETA0

D = "operation-alexandra/project/Alexandre/"
SIGMA = 50.0

def decode(data, wb):
    n = len(data) // wb
    img = np.zeros((n, wb * 2), np.uint8)
    for i, b in enumerate(data[:n * wb]):
        y, x = divmod(i, wb)
        img[y, x*2]   = ((b>>7)&1)|(((b>>3)&1)<<1)|(((b>>5)&1)<<2)|(((b>>1)&1)<<3)
        img[y, x*2+1] = ((b>>6)&1)|(((b>>2)&1)<<1)|(((b>>4)&1)<<2)|(((b>>0)&1)<<3)
    return img

def frames(name, wb, rows, order=None):
    data = open(D + name, "rb").read()
    fs = decode(data, wb).reshape(-1, rows, wb * 2)
    if rows == 16:      # sprites de 16 filas: el original las guarda alternando fila de la mitad alta y de la baja (bucle4_bytes_wss)
        fs = np.stack([np.concatenate([f[0::2], f[1::2]]) for f in fs])
    return [fs[i] for i in (order if order is not None else range(len(fs)))]

def sheet(frs, cw, ch):
    """frs: lista de matrices CPC (rows x w). Devuelve idx (ch x len*cw) en pixeles CPC."""
    out = np.zeros((ch, cw * len(frs)), np.uint8)
    for i, f in enumerate(frs):
        h, w = f.shape
        out[:h, i*cw:i*cw+w] = f
    return out

def renders():
    sets = {
        "bala":   sheet(frames("balas.bin", 2, 6, [0, 6, 7, 8, 9, 5]), 4, 8),       # 8x8 px MD por frame (el ultimo = bala enemiga BALA_VARYLIO)
        "rana":   sheet(frames("rana.bin", 4, 8), 8, 8),                             # 4 frames 16x8: correr, correr2, salto, aterrizaje
        "disparador": sheet(frames("disparador.bin", 4, 8), 8, 8),                    # 4 frames 16x8
        "planta":  sheet(frames("planta.bin", 4, 16), 8, 16),                         # 4 frames 16x16: cerrada .. abierta
        "torreta": sheet(frames("torreta.bin", 4, 16), 8, 16),                        # 3 frames 16x16
        "almeja": sheet(frames("almeja.bin", 4, 16), 8, 16),                         # 4 frames 16x16: abierta .. cerrada
        "bombona": sheet(frames("bombona.bin", 4, 16), 8, 16),                        # 1 frame 16x16 (motor de la puerta de la pantalla 7)
        "pulpo":  sheet(frames("pulpo-arr.bin", 4, 16), 8, 16),                       # cabeza: 6 frames 16x16
        "pulpo_aba": sheet(frames("pulpo-aba.bin", 4, 16), 8, 16),                    # pies: 6 frames 16x16
        "babosa": sheet(frames("babosa.bin", 4, 8), 8, 8),                           # 16x8
        "explo2": sheet(frames("explosion.bin", 4, 16), 8, 16),                       # explosion grande 16x16 (6 frames)
        "explo":  sheet(frames("explosion8.bin", 4, 8), 8, 8),                       # 16x8
    }
    cpc = [(0, 0, 0) if i == 0 else CPC_HW[k] for i, k in enumerate(PALETA0)]
    cpc = np.array(cpc, np.float32)
    proc = {}
    allpx = []
    for k, idx in sets.items():
        op = idx > 0
        rgb = mdgfx.edge_smooth(cpc[idx], valid=op, sigma=SIGMA)
        rgb = mdgfx.snap_md(np.repeat(rgb, 2, axis=1))
        opd = np.repeat(op, 2, axis=1)
        proc[k] = (rgb, opd)
        allpx.append(rgb[opd])
    return proc

def main():
    import build_sprites_md
    build_sprites_md.main()

if __name__ == "__main__":
    main()
