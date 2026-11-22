"""Utilidades comunes para convertir graficos CPC (Mode 0) a Mega Drive con mas calidad.
 - resolve_dither: sustituye tramas de 2 colores (damero / rayas de 1 px) por el color mezclado.
 - snap_md: ajusta RGB a los 8 niveles por canal de la VDP.
 - build_palette: elige la mejor paleta de N colores y devuelve (indices, paleta RGB).
Trabaja en "pixeles CPC" (ancho 160): se duplica horizontalmente al final.
"""
import numpy as np
from PIL import Image

MD_LEVELS = np.array([0, 36, 73, 109, 146, 182, 219, 255], dtype=np.float32)

def snap_md(rgb):
    idx = np.abs(rgb[..., None] - MD_LEVELS).argmin(-1)
    return MD_LEVELS[idx]

def resolve_dither(idx, rgb_of, keep0=False):
    """idx: matriz de indices de pen (h,w) en pixeles CPC. rgb_of: lista pen->(r,g,b).
    Devuelve (rgb float h,w,3, mask opaco)."""
    h, w = idx.shape
    pal = np.array(rgb_of, dtype=np.float32)
    rgb = pal[idx].copy()
    p = np.pad(idx, 2, mode='edge')
    c = p[2:-2, 2:-2]
    W, E, N, S = p[2:-2, 1:-3], p[2:-2, 3:-1], p[1:-3, 2:-2], p[3:-1, 2:-2]
    W2, E2, N2, S2 = p[2:-2, :-4], p[2:-2, 4:], p[:-4, 2:-2], p[4:, 2:-2]
    NW, NE, SW, SE = p[1:-3, 1:-3], p[1:-3, 3:-1], p[3:-1, 1:-3], p[3:-1, 3:-1]
    checker = (W == E) & (E == N) & (N == S) & (W != c) & (NW == c) & (NE == c) & (SW == c) & (SE == c)
    hstripe = (W == E) & (W != c) & (W2 == c) & (E2 == c) & (N == c) & (S == c)
    vstripe = (N == S) & (N != c) & (N2 == c) & (S2 == c) & (W == c) & (E == c)
    other = np.where(checker | hstripe, W, N)
    sel = checker | hstripe | vstripe
    if keep0:
        sel &= (c != 0) & (other != 0)
    mix = (pal[c] + pal[other]) / 2
    rgb[sel] = mix[sel]
    return rgb, sel

def build_palette(rgb, n, opaque=None, fixed=()):
    """Cuantiza a n colores MD (median cut sobre colores ya ajustados a la VDP).
    opaque: mascara de pixeles que cuentan. Devuelve (indices, paleta list n x (r,g,b))."""
    h, w, _ = rgb.shape
    snapped = snap_md(rgb)
    if opaque is None:
        opaque = np.ones((h, w), bool)
    img = Image.fromarray(snapped.astype(np.uint8), 'RGB')
    q = img.quantize(colors=n, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    pal = np.array(q.getpalette()[:n * 3], dtype=np.float32).reshape(-1, 3)
    pal = snap_md(pal)
    return np.array(q), pal


def edge_smooth(rgb, valid=None, sigma=60.0, radius=1, passes=1, hweight=1.0):
    """Suavizado bilateral (preserva bordes fuertes). rgb en pixeles CPC (h,w,3) float.
    valid: mascara de pixeles que participan (p.ej. sprite opaco)."""
    h, w, _ = rgb.shape
    cur = rgb.astype(np.float32)
    if sigma <= 0:                      # sin suavizado: pixeles exactos del original
        return cur
    if valid is None:
        valid = np.ones((h, w), bool)
    for _ in range(passes):
        pad = np.pad(cur, ((radius, radius), (radius, radius), (0, 0)), mode='edge')
        padv = np.pad(valid, radius, mode='edge')
        acc = np.zeros_like(cur); wsum = np.zeros((h, w), np.float32)
        for dy in range(-radius, radius + 1):
            for dx in range(-radius, radius + 1):
                nb = pad[radius + dy:radius + dy + h, radius + dx:radius + dx + w]
                nv = padv[radius + dy:radius + dy + h, radius + dx:radius + dx + w]
                d2 = ((nb - cur) ** 2).sum(-1)
                wt = np.exp(-d2 / (2 * sigma * sigma)) * nv
                if dx != 0:
                    wt = wt * hweight
                acc += nb * wt[..., None]; wsum += wt
        out = acc / np.maximum(wsum, 1e-6)[..., None]
        cur = np.where(valid[..., None], out, cur)
    return cur
