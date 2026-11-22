"""Todos los sprites (heroe, bala, babosa, explosion) con UNA paleta compartida de 15 colores + transparente (PAL2).
Uso (raiz): python tools/build_sprites_md.py   -> ports/md/res/{hero,bala,babosa,explo}.png
"""
import os, sys
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(__file__))
import mdgfx
import build_hero_md, build_enemies_md

def main():
    proc = {"hero": build_hero_md.render()}
    proc.update(build_enemies_md.renders())
    # los enemigos pesan x8 en la cuantizacion (el heroe domina en pixeles y se llevaria todos los colores)
    fixed = os.path.join(os.path.dirname(__file__), "sprite_palette.txt")
    if os.path.exists(fixed):       # paleta fija (la del heroe ya aprobado): los enemigos nuevos se ajustan a ella
        p15 = np.array([[int(v) for v in l.split()] for l in open(fixed) if l.strip() and not l.startswith('#')], np.float32)
    else:
      px = np.vstack([rgb[op] if k == 'hero' else np.tile(rgb[op], (8, 1)) for k, (rgb, op) in proc.items()])
      q = Image.fromarray(px.astype(np.uint8).reshape(-1, 1, 3), 'RGB').quantize(
        colors=15, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
      p15 = mdgfx.snap_md(np.array(q.getpalette()[:45], np.float32).reshape(-1, 3))
    pal = [0, 0, 0] + [int(v) for v in p15.flatten()]
    for k, (rgb, op) in proc.items():
        d = ((rgb[:, :, None, :] - p15[None, None]) ** 2).sum(-1)
        out = np.where(op, d.argmin(-1) + 1, 0).astype(np.uint8)
        im = Image.fromarray(out, 'P'); im.putpalette(pal + [0] * (768 - len(pal)))
        im.save(f"ports/md/res/{k}.png"); print(k, out.shape)
        if k in ("babosa", "almeja", "disparador", "planta", "torreta", "pulpo", "bombona"):      # version blanca: destello al recibir un disparo
            iw = Image.fromarray(np.where(op, 1, 0).astype(np.uint8), 'P'); iw.putpalette(pal + [0] * (768 - len(pal)))
            iw.save(f"ports/md/res/{k}_w.png")

if __name__ == "__main__":
    main()
