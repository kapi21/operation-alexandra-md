"""HUD original (tileset1 + supertiles hud_*) -> plano A de Mega Drive con paleta propia (PAL3).
Genera ports/md/src/hud_data.c/.h y docs/preview_hud.png.  Uso: python tools/export_md_hud.py
Reglas del original (H Pantallas-Tiles.asm): marco 5 filas; texto = glifo (pen 0 = trazo) rellenado con el
degradado del tile LUT (35 morado, 36 rojo1); barra 10 segmentos (tiles 12-14 / 28-30, vacio 15/31).
"""
import os, sys
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(__file__))
import build_map_md as bm
import mdgfx
from gen_sprite_palette import CPC_HW

TS1 = open("operation-alexandra/project/vs 1/tileset1.bin", "rb").read()
PENS = np.array([(0, 0, 0) if i < 2 else CPC_HW[k] for i, k in enumerate(bm.PALETA0)], np.uint8)  # pen0 y pen1 = negro
def raw(t): return bm.decode_cpc_tile(TS1[t*16:(t+1)*16])
def tile_rgb(t): return PENS[raw(t)]
# Letras que no tiene la fuente del original (para los idiomas). Codigo en los textos: 96 + posicion (los genera tools/export_md_texts.py).
EXTRA = "ÑÉÈÀÇÊÔÎ"
FONT_CODES = [chr(c) for c in range(32, 96)] + list(EXTRA)          # codigo 32..103 -> caracter
ACCENT = {'´': [0, 0, 0, 0, 1, 1, 0, 0], '`': [1, 1, 0, 0, 0, 0, 0, 0], '^': [1, 1, 0, 0, 1, 1, 0, 0], '~': [1, 1, 1, 1, 1, 1, 0, 0]}
def glyph_mask(ch):
    """Mascara 8x8 (True = trazo). Las letras con acento: la letra se comprime de 6 a 5 filas (se quita una fila repetida del medio) y
    baja a las filas 2-6; el acento va en la fila 0 y la 1 queda de aire. La Ç lleva la cedilla en las filas 6-7, que la fuente deja libres."""
    if ch in EXTRA:
        base, acc = {'Ñ': ('N', '~'), 'É': ('E', '´'), 'È': ('E', '`'), 'À': ('A', '`'), 'Ç': ('C', None), 'Ê': ('E', '^'), 'Ô': ('O', '^'), 'Î': ('I', '^')}[ch]
        m = glyph_mask(base)
        if acc is None:
            m = m.copy(); m[6, 2:4] = True; m[7, 0:2] = True
            return m
        rows = [m[r] for r in range(6)]
        drop = 4 if (rows[4] == rows[3]).all() or (rows[4] == rows[5]).all() else 3
        rows = [r for i, r in enumerate(rows) if i != drop]
        out = np.zeros((8, 8), bool)
        out[0] = np.array(ACCENT[acc], bool)
        for i, r in enumerate(rows): out[2 + i] = r
        return out
    if ch == '/':                     # la fuente del original no tiene '/' ni '=' dibujados
        m = np.zeros((8, 8), bool); m[0:2, 4:6] = True; m[2:4, 2:4] = True; m[4:6, 0:2] = True
        return m
    if ch == '=':
        m = np.zeros((8, 8), bool); m[1, 0:6] = True; m[4, 0:6] = True
        return m
    if ch in '[]':                    # barras de volumen de las opciones: '[' = cuadro lleno, ']' = cuadro vacio (3x6 como las letras)
        m = np.zeros((8, 8), bool); m[0:6, 0:6] = True
        if ch == ']': m[1:5, 2:4] = False
        return m
    return raw(ord(ch) if ch != ' ' else 0) == 0 if ch != ' ' else np.zeros((8, 8), bool)
def glyph_rgb(ch, lut):
    l = raw(lut)
    if ch == ' ': return PENS[raw(0)]
    m = glyph_mask(ch)
    return PENS[np.where(m, l, 1)]

PANEL = {
    "izq":     [(1,2),(6,0),(7,0),(8,0),(9,2)],
    "relleno": [(3,3),(0,0),(0,0),(0,0),(3,3)],
    "centro":  [(4,2),(6,0),(7,0),(8,0),(10,2)],
    "der":     [(3,5),(0,6),(0,7),(0,8),(3,11)],
}
LUT_PUR, LUT_RED = 35, 36
COLS, ROWS = 40, 5

def main():
    cells = [[None]*COLS for _ in range(ROWS)]
    def put_super(name, col):
        for r, (a, b) in enumerate(PANEL[name]):
            cells[r][col] = tile_rgb(a); cells[r][col+1] = tile_rgb(b)
    put_super("izq", 0)
    for c in range(2, 15, 2): put_super("relleno", c)
    put_super("centro", 16)
    for c in range(18, 33, 2): put_super("relleno", c)
    put_super("centro", 34); put_super("relleno", 36); put_super("der", 38)
    def text(s, row, col, lut):
        for i, ch in enumerate(s): cells[row][col+i] = glyph_rgb(ch, lut)
    text("HEALTH", 1, 5, LUT_PUR)
    text("HI-SCORE:", 1, 18, LUT_PUR)
    text("SCORE:", 2, 21, LUT_RED)
    text("0000", 1, 27, LUT_PUR); text("00", 1, 31, LUT_PUR)     # valores iniciales; los 00 finales son fijos
    text("0000", 2, 27, LUT_RED); text("00", 2, 31, LUT_RED)
    # barra inicial (10 segmentos llenos)
    BV = [12,12,12,13,13,13,13,14,14,14]
    for i, t in enumerate(BV):
        cells[2][5+i] = tile_rgb(t); cells[3][5+i] = tile_rgb(t + 16)

    dyn = {"bar_top": [tile_rgb(t) for t in (12,13,14)], "bar_bot": [tile_rgb(t) for t in (28,29,30)],
           "empty": [tile_rgb(15), tile_rgb(31)],
           "dig_pur": [glyph_rgb(str(d), LUT_PUR) for d in range(10)],
           "dig_red": [glyph_rgb(str(d), LUT_RED) for d in range(10)],
           "gameover": [glyph_rgb(ch, LUT_PUR) for ch in "GAME OVER"]}
    # fuente de los textos del protagonista (glifo + degradado COLOR_ROJO2 = tile LUT 37), ASCII 32..95, y triangulo de "pulsa una tecla"
    dyn["font"] = [glyph_rgb(c, 37) for c in FONT_CODES]
    dyn["tri"] = [tile_rgb(64)]
    # menu de pausa (Pinta_HUD_Input_Fin): PAUSE en COLOR_MORADO (35), opcion elegida COLOR_ROJO2 (37 = hud_font), la otra COLOR_ROJO1 (36); A..Z
    dyn["font_pur"] = [glyph_rgb(c, LUT_PUR) for c in FONT_CODES]
    dyn["font_r1"] = [glyph_rgb(c, LUT_RED) for c in FONT_CODES]
    # iconos de objeto que se lleva (cuadro libre del HUD: fila 1, col 36; stiles 2x2 del tileset1)
    import build_map as bmap, export_md_world as ew
    stl = bmap.parse_stiles(ew.BASE + "stiles-new1.asm"); ali = ew.stile_aliases(ew.BASE + "stiles-new1.asm")
    for name, lab in (("icon_lata", "dstile_lata"), ("icon_valvula", "dstile_valvulab")):
        st = stl[ali[lab]]; assert st["width"] == 2 and st["height"] == 2 and st["tileset"] == 1
        dyn[name] = [tile_rgb(t) for t in st["tiles"]]

    # paleta: colores unicos ajustados a MD (negro = indice 0)
    allt = [c for row in cells for c in row] + [t for v in dyn.values() for t in v]
    px = np.concatenate([t.reshape(-1, 3) for t in allt]).astype(np.float32)
    snapped = mdgfx.snap_md(px)
    uniq = np.unique(snapped, axis=0)
    uniq = np.array([u for u in uniq if tuple(u) != (0, 0, 0)])
    print("colores HUD (sin negro):", len(uniq))
    if len(uniq) > 15:
        q = Image.fromarray(uniq.astype(np.uint8).reshape(-1, 1, 3), 'RGB').quantize(15, method=Image.Quantize.MEDIANCUT)
        uniq = mdgfx.snap_md(np.array(q.getpalette()[:45], np.float32).reshape(-1, 3))
    pal = np.vstack([[0, 0, 0], uniq]).astype(np.float32)

    tiles, index = [], {}
    def reg(t, opaque=False):
        s = mdgfx.snap_md(t.astype(np.float32))
        d = ((s[:, :, None, :] - pal[None, None]) ** 2).sum(-1).argmin(-1).astype(np.uint8)
        if opaque: d[d == 0] = 15        # indice 15 = negro opaco (el 0 es transparente y deja ver el escenario)
        k = d.tobytes()
        if k not in index: index[k] = len(tiles); tiles.append(d)
        return index[k]
    hmap = [[reg(cells[r][c]) for c in range(COLS)] for r in range(ROWS)]
    out = {k: [reg(t, k == 'gameover') for t in v] for k, v in dyn.items()}
    print("tiles HUD:", len(tiles))

    # preview
    img = np.zeros((ROWS*8, COLS*8, 3), np.uint8)
    for r in range(ROWS):
        for c in range(COLS):
            img[r*8:r*8+8, c*8:c*8+8] = pal[tiles[hmap[r][c]]]
    Image.fromarray(img).resize((COLS*8*3, ROWS*8*3), Image.NEAREST).save("docs/preview_hud.png")

    def word(rgb):
        lv = [int(np.abs(mdgfx.MD_LEVELS - v).argmin()) for v in rgb]
        return (lv[2] << 9) | (lv[1] << 5) | (lv[0] << 1)
    with open("ports/md/src/hud_data.h", "w") as f:
        f.write("#ifndef HUD_DATA_H\n#define HUD_DATA_H\n#include <genesis.h>\n"
                f"#define HUD_NCHARS {len(FONT_CODES)}\n#define HUD_NTILES {len(tiles)}\n#define HUD_COLS {COLS}\n#define HUD_ROWS {ROWS}\n"
                "extern const u16 hud_pal[16];\nextern const u32 hud_tiles[][8];\nextern const u16 hud_map[HUD_COLS*HUD_ROWS];\n"
                "extern const u16 hud_bar_top[3], hud_bar_bot[3], hud_empty[2], hud_dig_pur[10], hud_dig_red[10], hud_gameover[9], hud_icon_lata[4], hud_icon_valvula[4], hud_font[HUD_NCHARS], hud_tri[1], hud_font_pur[HUD_NCHARS], hud_font_r1[HUD_NCHARS];   // fuentes: indice = codigo - 32 (ASCII 32..95 y 96.. = letras extra, ver export_md_texts.py)\n#endif\n")
    with open("ports/md/src/hud_data.c", "w") as f:
        f.write('// Generado por tools/export_md_hud.py\n#include "hud_data.h"\n')
        f.write("const u16 hud_pal[16] = {" + ",".join(f"0x{word(c):04X}" for c in pal) + "};\n")
        f.write("const u32 hud_tiles[][8] = {\n")
        for t in tiles:
            f.write("  {" + ",".join("0x" + "".join(f"{v:X}" for v in row) for row in t) + "},\n")
        f.write("};\nconst u16 hud_map[] = {\n")
        for r in hmap: f.write(",".join(str(v) for v in r) + ",\n")
        f.write("};\n")
        for k in ("bar_top", "bar_bot", "empty", "dig_pur", "dig_red", "gameover", "icon_lata", "icon_valvula", "font", "tri", "font_pur", "font_r1"):
            f.write(f"const u16 hud_{k}[{len(out[k])}] = {{" + ",".join(str(v) for v in out[k]) + "};\n")

if __name__ == "__main__":
    main()
