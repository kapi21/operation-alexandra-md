"""Pinta la VRAM de un CPC (modo 0) usando los registros del CRTC. Lo usan las herramientas de la intro."""
import numpy as np
import sys, os
sys.path.insert(0, os.path.dirname(__file__))
from gen_sprite_palette import CPC_HW

HW = dict(CPC_HW); HW[0x4F] = (255, 128, 255)       # la tabla del repo tiene mal el magenta pastel


def mode0_lut():
    lut = np.zeros((256, 2), np.uint8)
    for b in range(256):
        lut[b, 0] = ((b >> 7) & 1) | (((b >> 3) & 1) << 1) | (((b >> 5) & 1) << 2) | (((b >> 1) & 1) << 3)
        lut[b, 1] = ((b >> 6) & 1) | (((b >> 2) & 1) << 1) | (((b >> 4) & 1) << 2) | (((b >> 0) & 1) << 3)
    return lut
LUT = mode0_lut()


def pens(vram, crtc):
    """vram: 16 KB desde #C000. Devuelve (lineas, pixeles modo 0) con el indice de tinta."""
    crtc = [int(v) for v in crtc]
    r1, r6, r9 = crtc[1] or 40, crtc[6] or 25, (crtc[9] or 7) + 1
    start = ((crtc[12] & 3) << 8 | crtc[13]) * 2
    w = r1 * 2
    img = np.zeros((r6 * r9, w * 2), np.uint8)
    for cy in range(r6):
        for ry in range(r9):
            base = ry * 2048
            row = [vram[base + ((start + cy * w + x) & 0x7FF)] for x in range(w)]
            img[cy * r9 + ry] = LUT[np.array(row, np.uint8)].reshape(-1)
    return img


def rgb(idx, ink):
    pal = np.array([HW[k] for k in ink[:16]], np.uint8)
    return pal[idx]
