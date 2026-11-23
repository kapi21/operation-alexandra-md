"""Mapa de la pausa (boton C): miniaturas de las 49 pantallas de juego -> ports/md/src/map_data.c/.h
La posicion de cada pantalla sale de la navegacion del original (H Binarios.asm): rejilla de 10x10 sin incoherencias.
Cada pantalla (zona de juego 320x160) se reduce a 32x16 px = 4x2 tiles, asi el mapa entero ocupa justo la zona de juego (40x20 tiles).
Dos paletas de 15 colores (PAL0/PAL1 mientras se ve el mapa); el indice 0 (transparente) no se usa en ningun pixel, para que el mapa
tape la pantalla de juego del plano B. PAL0[15] = amarillo del marco de "estas aqui" (sprite de 4x2 tiles, en orden de columnas).
Uso (raiz): python tools/export_md_map.py      (escribe tambien docs/mapa_pausa_md.png, el mapa entero a 3x)
"""
import os, sys, io, contextlib
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(__file__))
import export_md_world as W
import build_map as bm, build_map_md as bmd, mdgfx
from gen_sprite_palette import CPC_HW
from export_md_bg import md_word

CW, CH = 32, 16          # pixeles por pantalla en el mapa
GRID = 10
YELLOW = np.array([255, 255, 0], np.float32)

def layout():
    src = open("operation-alexandra/project/H Binarios.asm", encoding="latin-1").read()
    nav = W.parse_nav(src)
    pos = {18: (0, 0)}; q = [18]; D = [(-1, 0), (1, 0), (0, -1), (0, 1)]
    while q:
        n = q.pop(0)
        for k, m in enumerate(nav.get(n, [-1] * 4)):
            if m < 0: continue
            p = (pos[n][0] + D[k][0], pos[n][1] + D[k][1])
            if m in pos: assert pos[m] == p, f"navegacion incoherente: {n} -> {m}"
            else: pos[m] = p; q.append(m)
    x0 = min(p[0] for p in pos.values()); y0 = min(p[1] for p in pos.values())
    pos = {n: (x - x0, y - y0) for n, (x, y) in pos.items()}
    assert max(p[0] for p in pos.values()) < GRID and max(p[1] for p in pos.values()) < GRID
    return pos

def thumbs(pos):
    stiles = bm.parse_stiles(W.BASE + "stiles-new1.asm")
    pal = np.array([(255, 128, 255) if i == 0 else CPC_HW[k] for i, k in enumerate(bmd.PALETA0)], np.float32)
    out = {}
    for n in pos:
        with contextlib.redirect_stdout(io.StringIO()):
            g = bm.parse_level(W.BASE + f"pantalla{n:02d}.asm", stiles)
        img = pal[W.render_idx(g)[48:208]].astype(np.uint8)           # zona de juego 320x160
        out[n] = mdgfx.snap_md(np.array(Image.fromarray(img).resize((CW, CH), Image.BOX), np.float32))
    return out

def wkmeans(x, w, k, it=40):
    """k-medias ponderado con arranque por el punto mas lejano (no se pierden los colores escasos pero vistosos: cajas, tuberias)"""
    c = [x[w.argmax()]]
    for _ in range(1, min(k, len(x))):
        d = ((x[:, None] - np.array(c)[None]) ** 2).sum(-1).min(1)
        c.append(x[(d * w).argmax()])
    c = np.array(c, np.float32)
    for _ in range(it):
        lab = ((x[:, None] - c[None]) ** 2).sum(-1).argmin(1)
        for i in range(len(c)):
            m = lab == i
            if m.any(): c[i] = (x[m] * w[m, None]).sum(0) / w[m].sum()
    return c

def main():
    pos = layout(); th = thumbs(pos)
    # tiles 8x8 de todas las miniaturas
    keys = [(n, ty, tx) for n in sorted(pos) for ty in range(CH // 8) for tx in range(CW // 8)]
    tiles = np.array([th[n][ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8] for n, ty, tx in keys])
    lab = np.array([0 if pos[n][1] <= 4 else 1 for n, ty, tx in keys])     # PAL0 = la base (filas 0-4), PAL1 = el pozo de hielo y las cuevas
    pals = []; idx = np.zeros(tiles.shape[:3], np.uint8)
    for gi in range(2):
        sel = tiles[lab == gi]; ncol = 13 if gi == 0 else 14            # + negro (indice 1); PAL0[15] = amarillo del marco
        u, cnt = np.unique(sel.reshape(-1, 3), axis=0, return_counts=True)
        pp = wkmeans(u, np.minimum(cnt, 24).astype(np.float32), ncol)     # peso limitado: si no, los azules del fondo se comen las cajas naranjas
        if len(pp) < ncol: pp = np.vstack([pp, np.zeros((ncol - len(pp), 3), np.float32)])
        pp = mdgfx.snap_md(np.vstack([[0, 0, 0], [0, 0, 0], pp] + ([YELLOW[None]] if gi == 0 else [])))
        pals.append(pp)
        d = ((sel[:, :, :, None, :] - pp[None, None, None, 1:15]) ** 2).sum(-1)   # nunca el 0 (transparente) ni el amarillo
        idx[lab == gi] = d.argmin(-1).astype(np.uint8) + 1
    # tiles unicos: 0 = negro liso (pantalla sin visitar / hueco), luego las miniaturas, al final las 8 del marco
    uniq = {}; order = []
    def add(t):
        k = t.tobytes()
        if k not in uniq: uniq[k] = len(order); order.append(t)
        return uniq[k]
    add(np.ones((8, 8), np.uint8))
    cell = {}
    for i, (n, ty, tx) in enumerate(keys):
        cell.setdefault(n, [0] * 8)[ty * 4 + tx] = (int(lab[i]) << 13) | add(idx[i])
    ntile = len(order)
    frame = np.zeros((CH, CW), np.uint8)
    frame[:2, :] = frame[-2:, :] = frame[:, :2] = frame[:, -2:] = 15
    for tx in range(4):              # sprite 4x2: tiles en orden de columnas
        for ty in range(2): order.append(frame[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8])
    print(f"mapa: {len(pos)} pantallas, {ntile} tiles + 8 del marco = {len(order)}")
    with open("ports/md/src/map_data.h", "w") as h:
        h.write("#ifndef MAP_DATA_H\n#define MAP_DATA_H\n#include <genesis.h>\n#include \"world_data.h\"\n"
                f"#define MAP_NTILES {len(order)}\n#define MAP_FRAME_TILE {ntile}     // 8 tiles del marco (sprite 4x2)\n"
                "extern const u32 map_tiles[MAP_NTILES][8];\nextern const u16 map_pal[2][16];\n"
                "extern const u8 mapPos[NUM_SCREENS][2];      // columna y fila (0..9) de cada pantalla en el mapa; 255 = no esta\n"
                "extern const u16 mapCell[NUM_SCREENS][8];    // 4x2 entradas de tilemap (paleta << 13 | tile del mapa)\n#endif\n")
    with open("ports/md/src/map_data.c", "w") as c:
        c.write('// Generado por tools/export_md_map.py\n#include "map_data.h"\n')
        c.write("const u16 map_pal[2][16] = {" + ",".join("{" + ",".join(f"0x{md_word(p):04X}" for p in pp) + "}" for pp in pals) + "};\n")
        c.write("const u32 map_tiles[MAP_NTILES][8] = {\n" + "".join("{" + ",".join("0x" + "".join(f"{v:X}" for v in row) for row in t) + "},\n" for t in order) + "};\n")
        c.write("const u8 mapPos[NUM_SCREENS][2] = {" + ",".join("{%d,%d}" % pos[n] if n in pos else "{255,255}" for n in range(51)) + "};\n")
        c.write("const u16 mapCell[NUM_SCREENS][8] = {" + ",".join("{" + ",".join(f"0x{v:04X}" for v in cell.get(n, [0] * 8)) + "}" for n in range(51)) + "};\n")
    # vista previa (todas visitadas)
    img = np.zeros((GRID * CH, GRID * CW, 3), np.float32)
    for i, (n, ty, tx) in enumerate(keys):
        x, y = pos[n]
        img[y * CH + ty * 8:y * CH + ty * 8 + 8, x * CW + tx * 8:x * CW + tx * 8 + 8] = pals[lab[i]][idx[i]]
    Image.fromarray(img.astype(np.uint8)).resize((GRID * CW * 3, GRID * CH * 3), Image.NEAREST).save("docs/mapa_pausa_md.png")

if __name__ == "__main__":
    main()
