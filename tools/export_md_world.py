"""Exporta TODAS las pantallas de juego (1..49) a ports/md/src/world_data.c/.h
Por pantalla: fondo suavizado (2 paletas por tile), colisiones (>=137 solido), navegacion, babosas del original.
Uso (raiz): python tools/export_md_world.py [n1 n2 ...]     (sin args: todas)
"""
import os, sys, re, io, contextlib
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(__file__))
import build_map as bm
import build_map_md as bmd
import mdgfx
from gen_sprite_palette import CPC_HW
from export_md_bg import kmeans, md_word, SIGMA, NPAL

BASE = "operation-alexandra/project/vs 1/pantallas/"
SOLID = 137
DEADLY = 132
# NIEVE (H Data.asm / Interrupciones.asm): en estas pantallas el original cambia las tintas de la zona del cielo cada 2 fotogramas
# (PALETA0..7: 3 grupos de tintas, solo una encendida de cada grupo -> el copo "cae"). Aqui los tiles de nieve se exportan con el
# indice de tinta como color (paleta 1 de la pantalla) y el juego recorre snowPal[8].
LIGHT_SCREENS = {18, 19, 20, 21, 27, 28, 29}      # efecto de luz (parpadeo / penumbra): fondo con paleta 0 solamente
SNOW_SCREENS = {1, 2, 3, 4, 5, 6, 17, 26}
# Zonas de paleta del original (interrupciones cada 52 lineas; HUD = 40 lineas): zona 1 = lineas 40-91 (paleta normal), zona 2 = 92-143, zona 3 = 144-195.
# 'nieve1' (pantallas 1,4,5,26) solo cambia las tintas de la zona 2; 'nieve2' (2,3,6,17) las de las zonas 2 y 3. Fuera de esas zonas los copos de nieve
# se ven con los colores normales (malvas, azules, blancos), no apagados. Fila de la rejilla y = linea/8 - 5: zona 2 = filas 7..12 (la 6 queda mitad y mitad), zona 3 = 13..19.
SNOW1 = {1, 4, 5, 26}
SNOW_ROWS = (0, 12, 23)      # nieve1 (1,4,5,26): la zona 3 (filas 13+) conserva los colores normales (cristales malvas, azules, blancos); nieve2: todo animado
SNOW_TILES = {26, 27, 40, 41, 42, 43, 47, 59, 60, 61, 62, 91, 127}      # tileset 1: stiles 109 (cielo) y 110 (cielo + banco de nieve)
# RAYO (H Interrupciones.asm, myInt2..4, 'beam'): desde la pantalla 33 la tinta 8 de toda la zona de juego alterna naranja (#4E) / amarillo (#4A)
# cada 2 fotogramas. Aqui los pixeles de la tinta 8 van al indice 15 de las dos paletas del fondo (reservado) y el juego cambia ese color.
BEAM_FROM = 33
BEAM_PEN = 8
BEAM_IDX = 15
def beam_rgb(hw): return mdgfx.snap_md(np.array([CPC_HW[hw]], np.float32))[0]

def snow_pal(step):
    """16 colores MD (indice = tinta; la tinta 0 se pasa al indice 14, que el original no usa). Grupos: tintas 2-5 blanco (4b),
    6-9 azul palido (5f), 10-13 malva (5d, mitad de velocidad); tinta 15 = banco de nieve blanco fijo."""
    hw = [0x54] * 16
    hw[14] = 0x5f; hw[15] = 0x4b
    hw[2 + step % 4] = 0x4b; hw[6 + step % 4] = 0x5f; hw[10 + step // 2] = 0x5d
    return mdgfx.snap_md(np.array([(0, 0, 0) if k == 0x54 else CPC_HW[k] for k in hw], np.float32))

def parse_nav(src):
    nav = {}
    def v(x): return int(x[1:], 2) if x[0] == '%' else int(x[1:], 16) if x[0] == '#' else int(x)
    for m in re.finditer(r'^PANTALLA_(\d+)\s*\n((?:[ \t]*;[^\n]*\n)*)[ \t]*DB\s+(%[01]+|\d+|#[0-9A-Fa-f]+)\s*,\s*(%[01]+|\d+|#[0-9A-Fa-f]+)', src, re.M):
        n = int(m.group(1)); a, b = v(m.group(3)), v(m.group(4))
        nav[n] = [n - (a >> 4) if a >> 4 else -1, n + (a & 15) if a & 15 else -1,
                  n - (b >> 4) if b >> 4 else -1, n + (b & 15) if b & 15 else -1]   # izq, der, arr, aba
    return nav

def parse_enemies(src):
    """Enemigos del original por pantalla: (y_md, x_md, rango_px, dir, tipo, cad).
    tipo: 0 babosa, 1 rana corredora, 2 almeja facil horiz., 3 almeja dificil horiz., 4 almeja facil vert., 5 almeja dificil vert., 6 disparador, 7 rana saltadora, 8 planta, 9/10 torreta (10 = TORRETA_I), 11 pulpo (cabeza 16x16 + pies 16x16 debajo), 12 pulpo que dispara. cad = 4o valor del original (cadencia)."""
    TYPES = {"BABOSA": 0, "BABOSA_IZQ": 0, "RANA_CORREDORA": 1, "RANA_CORREDORA_IZQ": 1,
             "ALMEJA_FACIL_DER": 2, "ALMEJA_FACIL_IZQ": 2, "ALMEJA_DIFICIL_DER": 3, "ALMEJA_DIFICIL_IZQ": 3,
             "ALMEJA_FACIL_ARR": 4, "ALMEJA_DIFICIL_ARR": 5, "DISPARADOR_DER": 6, "DISPARADOR_IZQ": 6,
             "RANA_SALTADORA": 7, "PLANTA": 8, "TORRETA": 9, "TORRETA_I": 10,
             "PULPO_ARR_IZQ": 11, "PULPO_ARR": 11, "PULPO_ARR_DISPARA": 12, "BOMBONA": 13}      # los pies (PULPO_ABA*) no se exportan: van pegados a la cabeza
    out = {}
    blocks = re.split(r'^PANTALLA_(\d+)\s*$', src, flags=re.M)
    for i in range(1, len(blocks), 2):
        n = int(blocks[i]); body = blocks[i + 1]
        body = body.split("fin enemigos")[0]
        lst = []
        lines = [l.split(';')[0].strip() for l in body.splitlines()]
        j = 0
        while j < len(lines):
            m = re.match(r'DB\s+(.+)$', lines[j], re.I)
            if m and j + 1 < len(lines) and re.match(r'DW\s+TIPO_(\w+)', lines[j + 1], re.I):
                t = re.match(r'DW\s+TIPO_(\w+)', lines[j + 1], re.I).group(1).upper()
                if t in TYPES:
                    parts = [p.strip() for p in m.group(1).split(',')]
                    try:
                        ev = [eval(re.sub(r'#([0-9A-Fa-f]+)', lambda mm: '0x' + mm.group(1), p)) for p in parts[:3]]
                        y, x, desp = ev
                        cad = eval(re.sub(r'#([0-9A-Fa-f]+)', lambda mm: '0x' + mm.group(1), parts[3])) if len(parts) > 3 else 1
                        ty = TYPES[t]
                        lst.append((y + 8, x * 4, desp if 4 <= ty < 11 else desp * 4,-1 if t.endswith("IZQ") else 1, ty, cad))
                    except Exception:
                        pass
                j += 2
            else:
                j += 1
        out[n] = lst
    return out

def parse_statics(src):
    """Objetos recogibles por pantalla: (id, kind, x, y, stile) con kind 0 botiquin, 1 arma (alcance largo), 2 objeto que se lleva."""
    out = {}
    blocks = re.split(r'^PANTALLA_(\d+)\s*$', src, flags=re.M)
    for i in range(1, len(blocks), 2):
        n = int(blocks[i]); body = blocks[i + 1]
        if "fin enemigos" not in body: continue
        body = body.split("fin enemigos")[1].split("fin objetos")[0]
        lines = [l.split(';')[0].strip() for l in body.splitlines()]
        for j, l in enumerate(lines):
            m = re.match(r'DB\s+(\d+)\s*,\s*(STA_\w+)\s*,\s*(\d+)\s*,\s*(\d+)', l, re.I)
            if m and j + 2 < len(lines):
                d = re.match(r'DW\s+(\w+)\s*,\s*\w+\s*,\s*(\w+)', lines[j + 1], re.I)
                tg = re.match(r'DB\s+(\d+)', lines[j + 2], re.I)
                tag = int(tg.group(1)) if tg else 0
                oid, typ, trig = int(m.group(1)), m.group(2).upper(), d.group(2).lower()
                kind = aux = None; draw = True
                if typ == "STA_OBJETO":
                    kind = {"objeto_vida_trigger": 0, "objeto_cogerpv_trigger": 1, "objeto_coger_trigger": 2}.get(trig); aux = 0
                elif typ == "STA_LLAVEINV" and oid == 5: kind, aux, draw = 3, 0, False       # deposito/generador (invisible)
                elif typ == "STA_LLAVE" and oid == 2: kind, aux = 4, 6                       # botonera que abre la puerta 6
                elif typ == "STA_LLAVE" and oid == 15: kind, aux = 4, 13                     # botonera de la 25: abre la puerta 13 (si la valvula esta puesta)
                elif typ == "STA_LLAVE" and oid == 14: kind, aux = 7, 0                      # valvula rota (pantalla 25): se cambia por la valvula buena
                elif typ == "STA_PUERTA" and oid in (6, 8, 13): kind, aux = 5, 0            # puertas de las pantallas 21, 7 (la abre la bombona) y 25
                elif typ == "STA_LLAVE" and oid == 16: kind, aux = 8, 0                      # botonera de la 7: TEXTO_4 mientras la puerta 8 siga cerrada
                elif typ == "STA_TEXTO" and oid == 1: kind, aux, draw = 6, tag, False        # zona de texto (TEXTO_1)
                elif typ == "STA_TEXTO" and oid == 18: kind, aux, draw = 10, 0, False       # jefe: TEXTO_5+6 y lanzamiento de las torretas
                if kind is not None:
                    out.setdefault(n, []).append((oid, kind, int(m.group(3)), int(m.group(4)), d.group(1), aux, draw))
    return out

def stile_aliases(path):
    """dsTile_Botiquin / dstile_lata ... -> numero de stile (etiquetas encadenadas antes de dstile_N)"""
    out = {}; pend = []
    for l in open(path, encoding='latin-1'):
        l = l.split(';')[0].strip()
        if not l: continue
        m = re.match(r'^dstile_(\d+)', l, re.I)
        if m:
            for a in pend: out[a] = m.group(1)
            out['dstile_' + m.group(1)] = m.group(1)
            pend = []; continue
        m = re.match(r'^(\w+)$', l)
        if m: pend.append(m.group(1).lower()); continue
        pend = []
    return out

# M del logo del titulo (tintas del CPC por pixel de modo 0: 7 rojo, 4 granate, C naranja, E amarillo, 1 negro), hecha con la N y la X del logo
LOGO_M = ("EC111EC1", "C7111C71", "C771C774", "77717774", "77777774", "C7777774", "77777774", "77777774",
          "77777774", "77747774", "77747774", "77444774", "77444774", "44411444", "44411444", "11111111")

_TS = None
def render_idx(grid):
    global _TS
    if _TS is None:
        _TS = []
        for pth in (bm.TILESET0_PATH, bm.TILESET1_PATH):
            data = open(pth, 'rb').read()
            _TS.append([bmd.decode_cpc_tile(data[i*16:(i+1)*16]) for i in range(len(data)//16)])
    img = np.ones((224, 320), dtype=np.uint8)   # celdas vacias = tinta 1 (negro); la tinta 0 de los tiles es magenta pastel
    for y in range(24):
        for x in range(40):
            v = grid[y][x]
            if v == 0: continue
            t = _TS[(v >> 8) & 1]; k = v & 0xFF
            if k < len(t):
                yy = (y + bmd.Y_OFFSET_TILES) * 8
                img[yy:yy+8, x*8:x*8+8] = t[k]
    return img

def export_screen(n, stiles, objs=(), alias=None):
    path = BASE + f"pantalla{n:02d}.asm"
    with contextlib.redirect_stdout(io.StringIO()):
        grid = bm.parse_level(path, stiles)
    import copy
    gfull = copy.deepcopy(grid); foot = []     # huella de cada objeto: (fila, col) en el mapa MD
    for (oid, kind, ox, oy, lab, aux, draw) in objs:
        st = stiles.get((alias or {}).get(lab.lower(), lab.lower().replace('dstile_', '')))
        if st is None and lab.lower() == 'dstile_texto18':      # zona invisible de texto (H Data.asm: header %00000111 = 1x7)
            st = {"width": 1, "height": 7, "tileset": 0, "tiles": []}
        if st is None:
            print(f"  aviso: stile {lab} no encontrado"); foot.append((oid, kind, ox, oy, 0, 0, [], aux)); continue
        cells = []
        if draw:
            for ty in range(st["height"]):
                for tx in range(st["width"]):
                    gx, gy = ox + tx, oy + ty - 1
                    if 0 <= gx < 40 and 0 <= gy < 24:
                        gfull[gy][gx] = (st["tileset"] << 8) | st["tiles"][ty * st["width"] + tx]
                    cells.append((gy + bmd.Y_OFFSET_TILES, gx))
        foot.append((oid, kind, ox, oy + 1, st["width"], st["height"], cells, aux))
    pal = [(255, 128, 255) if i == 0 else CPC_HW[k] for i, k in enumerate(bmd.PALETA0)]      # pen 0 = tinta #4F = magenta pastel (verificado en el original: puntos rosas de los cristales); CPC_HW[0x4f] esta mal (verde)
    def to_tiles(g, idx=None):
        idx = (render_idx(g) if idx is None else idx)[:, ::2]
        rgb = mdgfx.edge_smooth(np.array(pal, np.float32)[idx], sigma=SIGMA)
        rgb = mdgfx.snap_md(np.repeat(rgb, 2, axis=1))
        H, W = rgb.shape[:2]
        return rgb.reshape(H // 8, 8, W // 8, 8, 3).transpose(0, 2, 1, 3, 4).reshape(-1, 8, 8, 3)
    if n == 0:      # "MD" junto a ALEXANDRA (filas 2-3 del original): la D es la del logo y la M, que el logo no tiene, se dibuja con su estilo
        for ty in range(2):
            for tx in range(2): gfull[2 + ty][32 + tx] = (1 << 8) | ((0x62, 0x63), (0x7b, 0x73))[ty][tx]
        idx0 = render_idx(gfull).copy()
        y0 = (2 + bmd.Y_OFFSET_TILES) * 8
        for r, row in enumerate(LOGO_M):
            for c, ch in enumerate(row): idx0[y0 + r, 240 + 2 * c: 242 + 2 * c] = int(ch, 16)
        tiles = to_tiles(gfull, idx0)
    else:
        tiles = to_tiles(gfull)
    if n == 0:      # estrella del titulo (Pinta_Supertile_HL en fila 0, col 29 -> filas MD 1-2, fuera de la rejilla de 24 filas)
        fk = [[0] * 40 for _ in range(24)]
        for ty in range(2):
            for tx in range(2): fk[ty][29 + tx] = (1 << 8) | (92 + ty * 2 + tx)
        ft = to_tiles(fk)
        for ty in range(2):
            for tx in range(2): tiles[(1 + ty) * 40 + 29 + tx] = ft[(2 + ty) * 40 + 29 + tx]
    nmap = len(tiles)
    def pen_tiles(g):       # tinta original de cada pixel, troceada igual que to_tiles
        idx = np.repeat(render_idx(g)[:, ::2], 2, axis=1)
        return idx.reshape(28, 8, 40, 8).transpose(0, 2, 1, 3).reshape(-1, 8, 8)
    beam = n >= BEAM_FROM
    if beam: pens = pen_tiles(gfull)
    if foot:
        base = to_tiles(grid)
        extra = [base[r * 40 + c] for f in foot for (r, c) in f[6]]
        if extra:
            tiles = np.concatenate([tiles, np.array(extra)])
            if beam:
                pb = pen_tiles(grid)
                pens = np.concatenate([pens, np.array([pb[r * 40 + c] for f in foot for (r, c) in f[6]])])
    beammask = (pens == BEAM_PEN) if beam else np.zeros(tiles.shape[:3], bool)
    beam = bool(beammask.any())        # solo se reserva el indice 15 si la pantalla tiene tinta 8
    if beam and beammask.any(): print(f'  pantalla {n}: rayo (tinta {BEAM_PEN}) en {int(beammask.any((1, 2)).sum())} tiles')
    feat = np.concatenate([tiles.mean((1, 2)), tiles.std((1, 2))], 1)
    snowmask = np.zeros(len(tiles), bool); snowpen = np.zeros(tiles.shape[:3], np.uint8)
    if n in SNOW_SCREENS:
        render_idx(grid)
        for y in range(24):
            for x in range(40):
                v = gfull[y][x]
                if v and (v >> 8) & 1 and (v & 0xFF) in SNOW_TILES and SNOW_ROWS[0] <= y <= (SNOW_ROWS[1] if n in SNOW1 else SNOW_ROWS[2]):
                    i = (y + bmd.Y_OFFSET_TILES) * 40 + x
                    snowmask[i] = True
                    tp = _TS[1][v & 0xFF]
                    snowpen[i] = np.where(tp == 0, 14, tp)
        lab = np.where(snowmask, 1, 0)
    elif n in LIGHT_SCREENS:
        lab = np.zeros(len(tiles), int)          # una sola paleta: la 1 la usan los sprites del juego (efecto de luz sin HInt)
    else:
        lab = kmeans(feat, NPAL)
    pals, remap = [], np.zeros(tiles.shape[:3], np.uint8)
    for g in range(NPAL):
        if n in SNOW_SCREENS and g == 1:
            pals.append(snow_pal(0)); remap[snowmask] = snowpen[snowmask]; continue
        sel = tiles[lab == g]
        if len(sel) == 0:
            pals.append(np.zeros((16, 3), np.float32)); continue
        bsel = beammask[lab == g]
        px = sel[~bsel] if beam else sel.reshape(-1, 3); nz = px[(px.sum(1) > 0)]
        if len(nz) == 0: nz = np.array([[255, 255, 255]], np.float32)
        if n in LIGHT_SCREENS:      # una sola paleta de 15 colores: sin ponderar, el azul/gris del fondo se come los cristales (malva, azul claro, blanco). Se limita el peso de cada color
            u, cnt = np.unique(nz.astype(np.uint8), axis=0, return_counts=True)
            nz = np.repeat(u, np.minimum(cnt, 40), axis=0).astype(np.float32)
        ncol = 14 if beam else 15        # con rayo, el indice 15 queda reservado para la tinta 8
        q = Image.fromarray(nz.astype(np.uint8).reshape(-1, 1, 3), 'RGB').quantize(ncol, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
        pp = np.array(q.getpalette()[:ncol * 3], dtype=np.float32).reshape(-1, 3)
        if len(pp) < ncol: pp = np.vstack([pp, np.zeros((ncol - len(pp), 3), np.float32)])
        pp = mdgfx.snap_md(np.vstack([[0, 0, 0], pp]))
        if beam: pp = np.vstack([pp, beam_rgb(0x4E)[None]])
        pals.append(pp)
        d = ((sel[:, :, :, None, :] - pp[None, None, None, :ncol + 1]) ** 2).sum(-1)
        r = d.argmin(-1).astype(np.uint8)
        if beam: r[bsel] = BEAM_IDX
        remap[lab == g] = r
    uniq, order, tmap = {}, [], []
    for i in range(len(tiles)):
        key = (int(lab[i]), remap[i].tobytes())
        if key not in uniq: uniq[key] = len(order); order.append(key)
        tmap.append((uniq[key], key[0]))
    col = np.zeros((28, 40), np.uint8)
    # las taquillas (stile 13) SON solidas: sirven de escalon (p.ej. pantalla 22 hacia el botiquin)
    for y in range(24):
        for x in range(40):
            v = grid[y][x]
            if v and (v & 0xFF) >= SOLID:
                col[y + bmd.Y_OFFSET_TILES, x] = 1
            elif v and (v & 0xFF) >= DEADLY:        # durezas que matan (DUREZAS_MATAN=132..136): solidas y hacen dano
                col[y + bmd.Y_OFFSET_TILES, x] = 2
                print(f'  pantalla {n}: tile mortal {v & 0xFF} en fila {y} col {x}')
    rest, off = [], nmap
    sts = []
    for (oid, kind, ox, oy, w, h, cells, aux) in foot:
        sts.append((oid, kind, ox, oy, w, h, len(rest), aux))
        rest += tmap[off:off + len(cells)]; off += len(cells)
    # MODO MD: zona de cielo nevado por columna (primera racha de tiles de nieve desde arriba): [fila superior, fila inferior + 1], 0 = sin cielo
    sky = np.zeros((40, 2), np.uint8)
    if n in SNOW_SCREENS:
        for x in range(40):
            rows = [r for r in range(28) if snowmask[r * 40 + x]]
            if rows:
                top = bot = rows[0]
                while bot + 1 < 28 and snowmask[(bot + 1) * 40 + x]: bot += 1
                sky[x] = (top, bot + 1)
    return pals, order, tmap[:nmap], col, sts, rest, beam, sky

def main():
    nums = [int(a) for a in sys.argv[1:]] or list(range(0, 51))
    src = open("operation-alexandra/project/H Binarios.asm", encoding="latin-1").read()
    nav, ens = parse_nav(src), parse_enemies(src)
    stat = parse_statics(src); alias = stile_aliases(BASE + 'stiles-new1.asm')
    stiles = bm.parse_stiles(BASE + "stiles-new1.asm")
    # supertiles que el juego define en H Data.asm (no en stiles-new1.asm): el cuerpo del jefe (pantalla 41, 6x6, tileset 1) y la estrella del final (pantalla 50)
    stiles['boss'] = {"tileset": 1, "width": 6, "height": 6, "tiles": [0, 177, 178, 179, 180, 0] + list(range(181, 205)) + [0, 205, 206, 207, 208, 0]}
    stiles['estrella'] = {"tileset": 1, "width": 2, "height": 2, "tiles": [92, 93, 94, 95]}
    stat.setdefault(41, []).append((20, 9, 17, 10, 'dstile_boss', 0, True))         # decorado (kind 9): pinta_boss -> Pinta_Supertile_HL en (fila 10, col 17)
    stat.setdefault(50, []).append((21, 9, 29, 3, 'dstile_estrella', 0, True))      # decorado del final (fila 3, col 29)
    h = open("ports/md/src/world_data.h", "w")
    c = open("ports/md/src/world_data.c", "w")
    h.write("#ifndef WORLD_DATA_H\n#define WORLD_DATA_H\n#include <genesis.h>\n#define NUM_SCREENS 51\n"
            "typedef struct { s16 y, x, range; s8 dir; u8 type, cad; } EnemyDef;   // type: 0 babosa, 1 rana corredora, 2/3 almeja facil/dificil horiz., 4/5 vert.\n"
            "typedef struct { u8 id, kind, col, row, w, h; u16 rest; u8 aux; } StaticDef;   // kind: 0 botiquin, 1 arma, 2 objeto que se lleva, 3 generador, 4 botonera, 5 puerta, 6 texto\n"
            "typedef struct { const u32 (*tiles)[8]; u16 ntiles; const u16* map; const u16 (*pal)[16]; const u8* col;\n"
            "                 s8 nav[4]; u8 nEn; const EnemyDef* en; u8 nSt; const StaticDef* st; const u16* rest; u8 beam; } ScreenDef;   // beam: el indice 15 de PAL0/PAL1 es la tinta 8 (rayo)\n"
            "extern const ScreenDef screens[NUM_SCREENS];\nextern const u16 snowPal[8][16];\nextern const u16 beamCol[2];\nextern const u8 snowSky[NUM_SCREENS][40][2];   // MODO MD: por columna, filas [arriba, abajo) del cielo nevado (0,0 = sin cielo)\n#endif\n")
    c.write('// Generado por tools/export_md_world.py\n#include "world_data.h"\n')
    maxt = 0; counts = {}; stn = {}; beams = {}; skies = {}
    for n in nums:
        pals, order, tmap, col, sts, rest, bm_, sky_ = export_screen(n, stiles, stat.get(n, []), alias)
        counts[n] = len(order); maxt = max(maxt, len(order)); print(f"pantalla {n}: {len(order)} tiles", flush=True)
        c.write(f"static const u16 pal{n}[2][16] = {{" + ",".join("{" + ",".join(f"0x{md_word(p):04X}" for p in pp) + "}" for pp in pals) + "};\n")
        c.write(f"static const u32 til{n}[][8] = {{\n")
        for key in order:
            r = np.frombuffer(key[1], np.uint8).reshape(8, 8)
            c.write("{" + ",".join("0x" + "".join(f"{v:X}" for v in row) for row in r) + "},\n")
        c.write("};\n")
        c.write(f"static const u16 map{n}[] = {{" + ",".join(f"0x{(g << 13) | t:04X}" for t, g in tmap) + "};\n")
        c.write(f"static const u8 col{n}[] = {{" + ",".join(str(int(v)) for v in col.flatten()) + "};\n")
        if sts:
            c.write(f"static const u16 rest{n}[] = {{" + ",".join(f"0x{(g << 13) | t:04X}" for t, g in rest) + "};\n")
            c.write(f"static const StaticDef st{n}[] = {{" + ",".join("{%d,%d,%d,%d,%d,%d,%d,%d}" % q for q in sts) + "};\n")
        stn[n] = sts; beams[n] = bm_; skies[n] = sky_
        el = ens.get(n, [])
        if el:
            c.write(f"static const EnemyDef en{n}[] = {{" + ",".join("{%d,%d,%d,%d,%d,%d}" % e for e in el) + "};\n")
    c.write("\nconst u16 snowPal[8][16] = {" + ",".join("{" + ",".join(f"0x{md_word(p):04X}" for p in snow_pal(k)) + "}" for k in range(8)) + "};\n")
    c.write("const u16 beamCol[2] = {" + ",".join(f"0x{md_word(beam_rgb(k)):04X}" for k in (0x4E, 0x4A)) + "};      // rayo: naranja / amarillo\n")
    c.write("const u8 snowSky[NUM_SCREENS][40][2] = {" + ",".join("{" + ",".join("{%d,%d}" % tuple(skies[k][x]) if k in skies else "{0,0}" for x in range(40)) + "}" for k in range(51)) + "};\n")
    c.write("\nconst ScreenDef screens[NUM_SCREENS] = {\n")
    for n in range(51):
        if n in nums:
            nv = nav.get(n, [-1] * 4); el = ens.get(n, [])
            c.write(f"  [{n}] = {{ til{n}, {counts[n]}, map{n}, pal{n}, col{n}, {{{','.join(map(str, nv))}}}, {len(el)}, {'en%d' % n if el else 'NULL'}, {len(stn[n])}, {'st%d' % n if stn[n] else 'NULL'}, {'rest%d' % n if stn[n] else 'NULL'}, {int(beams[n])} }},\n")
    c.write("};\n")
    h.close(); c.close()
    print("max tiles:", maxt)

if __name__ == "__main__":
    main()
