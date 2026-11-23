"""Pantalla de carga e intro del original (disco operation-alexandra.dsk) -> ports/md/src/intro_data.c/.h
- Pantalla de carga: LOADERSP.SCR con la paleta que le pone el cargador (DISC.BIN, tabla en #0BD0).
- Intro: DISC.BIN desde #118B ejecutada en un Z80 emulado (tools/cpc_intro_emu.py) hasta que salta al juego. Se graba como una
  "pelicula": por fotograma (50 Hz), las celdas de 8x8 que cambian y las 16 tintas. Solo se guardan los estados de celda que duran
  3 fotogramas o mas (los borrados/dibujos a rayas de las transiciones ocurren con la paleta casi a negro y multiplicaban los tiles).
  El sonido (musica + chasquidos de los dialogos) sale de los registros del AY capturados en cada fotograma -> FM como la musica del juego.
Tiles: el indice de color MD = tinta del CPC (pen 0 = indice 0, que muestra el color de fondo = PAL0[0]); la pantalla CPC (25 filas)
va en las filas 1..25 del plano con desplazamiento vertical de 4 px (centrada en 224 lineas); fuera, un tile liso con el color del borde (PAL1[1]).
Uso (raiz): python tools/export_md_intro.py
"""
import os, sys
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(__file__))
import dsk_extract, cpc_intro_emu, cpc_render as cr, mdgfx
import export_md_sound as snd

DSK = "operation-alexandra/operation-alexandra.dsk"
STABLE = 3
LOADER_PAL_ADDR = 0x0BD0            # tabla de 17 tintas (pen 15..0 y borde) que usa el cargador tras cargar la pantalla
INTRO_PATCH = '0,3,4'               # parches FM por canal AY: A = chasquidos del dialogo (parche 0 de efectos), B = bajo (3), C = melodia (4)


def md_word(rgb):
    lv = [int(np.abs(mdgfx.MD_LEVELS - v).argmin()) for v in rgb]
    return (lv[2] << 9) | (lv[1] << 5) | (lv[0] << 1)


def ink_word(hw): return md_word(cr.HW[int(hw)])


def cells_of(pens200x160):
    p = np.repeat(pens200x160, 2, axis=1)                    # modo 0: pixel doble de ancho -> 320
    return p.reshape(25, 8, 40, 8).transpose(0, 2, 1, 3).reshape(1000, 8, 8)


def tile_hex(t): return "{" + ",".join("0x" + "".join(f"{v:X}" for v in row) for row in t) + "}"


# "MD" bajo la estrella y CPCRETRODEV'18, con la D bajo la ultima A del logo. Letra del logo de la carga = la del titulo con
# algunas filas repetidas (22 en vez de 16): la D se copia de ALEXANDRA y la M es la del titulo (export_md_world.LOGO_M) estirada igual.
MD_X, MD_Y, D_SRC = 136, 44, (128, 9)
M_ROWS = [0, 1, 1, 2, 3, 3, 4, 5, 5, 6, 7, 8, 8, 9, 9, 10, 11, 11, 12, 13, 13, 14]
def stamp_md(pens, rgb):
    from export_md_world import LOGO_M
    pens = pens.copy()
    pen_of = lambda c: int(pens[(rgb == c).all(-1)][0])
    m_pen = {'1': pen_of((0, 0, 0)), '7': pen_of((255, 0, 0)), '4': pen_of((128, 0, 0)), 'C': pen_of((255, 128, 0)), 'E': pen_of((255, 255, 0))}
    black = m_pen['1']
    glyph = np.full((22, 16), black, pens.dtype)
    for r, mr in enumerate(M_ROWS): glyph[r, :8] = [m_pen[ch] for ch in LOGO_M[mr]]
    glyph[:, 8:] = pens[D_SRC[1]:D_SRC[1] + 22, D_SRC[0]:D_SRC[0] + 8]
    ink = glyph != black
    edge = np.zeros((24, 18), bool)                     # contorno negro de 1 pixel para que se lea sobre el dibujo
    for dy in range(3):
        for dx in range(3): edge[dy:dy + 22, dx:dx + 16] |= ink
    pens[MD_Y - 1:MD_Y + 23, MD_X - 1:MD_X + 17][edge] = black
    pens[MD_Y:MD_Y + 22, MD_X:MD_X + 16][ink] = glyph[ink]
    return pens

def main():
    files = {n: d for n, d in ((n, dsk_extract.amsdos(d)[0]) for n, d in dsk_extract.files(dsk_extract.read_dsk(DSK)))}
    disc = files['DISC.BIN']
    # --- pantalla de carga ---
    t = disc[LOADER_PAL_ADDR - 0x965: LOADER_PAL_ADDR - 0x965 + 17]
    ld_ink = [0] * 17
    for i in range(16): ld_ink[15 - i] = 0x40 | t[i]
    ld_ink[16] = 0x40 | t[16]
    scr = np.frombuffer(files['LOADERSP.SCR'], np.uint8)
    ld_pens = cr.pens(scr, [0, 40, 46, 0, 0, 0, 25, 30, 0, 7, 0, 0, 0x30, 0])
    ld_cells = cells_of(stamp_md(ld_pens, cr.rgb(ld_pens, ld_ink)))
    ld_tiles, ld_idx, ld_map = [], {}, []
    for c in ld_cells:
        k = c.tobytes()
        if k not in ld_idx: ld_idx[k] = len(ld_tiles); ld_tiles.append(c)
        ld_map.append(ld_idx[k])
    print("pantalla de carga:", len(ld_tiles), "tiles; tintas", [hex(x) for x in ld_ink])
    Image.fromarray(cr.rgb(cr.pens(scr, [0, 40, 46, 0, 0, 0, 25, 30, 0, 7, 0, 0, 0x30, 0]), ld_ink)).save("docs/original_pantalla_carga.png")

    # --- intro ---
    r = cpc_intro_emu.run(files)
    v, crt, ink, ay = r['vram'], r['crtc'], r['ink'], r['ay']
    F = len(v)
    allc = np.array([cells_of(cr.pens(v[f], crt[f])) for f in range(F)])      # F x 1000 x 8 x 8
    flat = allc.reshape(F, 1000, 64)
    tiles, tidx = [np.zeros((8, 8), np.uint8)], {np.zeros((8, 8), np.uint8).tobytes(): 0}   # tile 0 = vacio (tinta 0)
    events = [[] for _ in range(F)]
    for i in range(1000):
        col = flat[:, i]
        cur = tidx[np.zeros(64, np.uint8).tobytes()] if False else None
        last = 0                      # al empezar, la celda esta 'vacia' (todo con la paleta a negro)
        f = 0
        while f < F:
            g = f
            while g + 1 < F and (col[g + 1] == col[f]).all(): g += 1
            if g - f + 1 >= STABLE or g == F - 1:
                k = col[f].tobytes()
                if k not in tidx: tidx[k] = len(tiles); tiles.append(col[f].reshape(8, 8))
                if tidx[k] != last: events[f].append((i, tidx[k])); last = tidx[k]
            f = g + 1
    nev = sum(len(e) for e in events)
    print("intro:", F, "fotogramas,", len(tiles), "tiles,", nev, "cambios de celda")
    # paletas (16 tintas + borde) cuando cambian
    pal_f, pals = [], []
    prev = None
    for f in range(F):
        w = [ink_word(ink[f][k]) for k in range(17)]
        if w != prev: pal_f.append(f); pals.append(w); prev = w
    print("cambios de paleta:", len(pals))
    # sonido
    rows = [(list(map(int, ay[f])), [int(ay[f][8 + c]) & 15 if not (ay[f][8 + c] & 16) else 13 for c in range(3)]) for f in range(F)]
    sdata, sn = snd.music_rows(rows)
    sdata += bytes((0, 0, 127) * 3 + (0xF0,))                # ultimo fotograma en silencio (la cancion 'repite' ese)
    # El canal A del AY son los chasquidos del dialogo (la melodia solo usa B y C): van aparte, ligados al fotograma de la pelicula,
    # para que la musica siga sonando seguida aunque el jugador pase de pagina (como en el original, donde la musica va por interrupciones).
    sdata = bytearray(sdata)
    click = bytearray()
    for f in range(sn + 1):
        click += sdata[f * 10: f * 10 + 3]; sdata[f * 10: f * 10 + 3] = bytes((0, 0, 127))
    # paginas: (empieza a escribir, espera con triangulo, fundido de salida) segun los puntos de control del emulador
    mk = r['marks']; pages = []
    for i, (f, k) in enumerate(mk):
        if k == 'escribe' and i + 2 < len(mk) and mk[i + 1][1] == 'espera' and mk[i + 2][1] == 'fundido':
            pages.append((f, mk[i + 1][0], mk[i + 2][0]))
    print("paginas:", pages)
    stats = [sum(1 for k in range(1, F) if (ay[k][8 + c] & 15) > (ay[k - 1][8 + c] & 15) + 2) for c in range(3)]
    print("re-disparos por canal AY:", stats)

    # --- salida ---
    with open("ports/md/src/intro_data.h", "w") as h:
        h.write("#ifndef INTRO_DATA_H\n#define INTRO_DATA_H\n#include <genesis.h>\n#include \"sound_data.h\"\n// Generado por tools/export_md_intro.py\n"
                f"#define LD_NTILES {len(ld_tiles)}\n#define IN_NTILES {len(tiles)}\n#define IN_FRAMES {F}\n#define IN_NPALS {len(pals)}\n"
                "extern const u16 ld_pal[17];            // pantalla de carga: 16 tintas + borde (colores MD)\n"
                "extern const u32 ld_tiles[][8];\nextern const u16 ld_map[1000];       // 40x25, indice de tile\n"
                "extern const u32 in_tiles[][8];\n"
                "extern const u16 in_fev[IN_FRAMES + 1]; // primer cambio de cada fotograma en in_ev\n"
                "extern const u16 in_ev[];               // pares (celda 0..999, tile)\n"
                "extern const u16 in_palf[IN_NPALS];     // fotograma de cada cambio de paleta\n"
                "extern const u16 in_pals[IN_NPALS][17];\n"
                f"#define IN_NPAGES {len(pages)}\n"
                "extern const u16 in_pages[IN_NPAGES][3];  // por pagina: fotograma en que empieza a escribir, en que espera (triangulo) y en que funde\n"
                "extern const u8 in_click[];              // chasquidos del dialogo: 3 bytes por fotograma (canal FM 1: freq u16, TL | 0x80 = re-disparo)\n"
                "extern const SongDef song_intro;         // musica de la intro (canales B y C del AY)\n#endif\n")
    with open("ports/md/src/intro_data.c", "w") as c:
        c.write('// Generado por tools/export_md_intro.py\n#include "intro_data.h"\n')
        c.write("const u16 ld_pal[17] = {" + ",".join(f"0x{ink_word(k):04X}" for k in ld_ink) + "};\n")
        c.write("const u32 ld_tiles[][8] = {\n" + ",\n".join(tile_hex(t) for t in ld_tiles) + "};\n")
        c.write("const u16 ld_map[1000] = {" + ",".join(map(str, ld_map)) + "};\n")
        c.write("const u32 in_tiles[][8] = {\n" + ",\n".join(tile_hex(t) for t in tiles) + "};\n")
        offs, ev = [0], []
        for e in events:
            for (i, k) in e: ev += [i, k]
            offs.append(len(ev) // 2)
        c.write("const u16 in_fev[IN_FRAMES + 1] = {" + ",".join(map(str, offs)) + "};\n")
        c.write(f"const u16 in_ev[{len(ev)}] = {{" + ",".join(map(str, ev)) + "};\n")
        c.write("const u16 in_palf[IN_NPALS] = {" + ",".join(map(str, pal_f)) + "};\n")
        c.write("const u16 in_pals[IN_NPALS][17] = {" + ",".join("{" + ",".join(f"0x{x:04X}" for x in p) + "}" for p in pals) + "};\n")
        c.write("const u16 in_pages[IN_NPAGES][3] = {" + ",".join("{%d,%d,%d}" % pg for pg in pages) + "};\n")
        c.write(snd.carr("in_click", click))
        c.write(snd.carr("song_intro_data", sdata))
        c.write(f"const SongDef song_intro = {{ song_intro_data, {sn + 1}, {sn}, {{{INTRO_PATCH}}} }};\n")


if __name__ == "__main__":
    main()
