"""MODO MD: cielo con parallax para las pantallas de nieve (1-6, 17, 26) -> ports/md/src/sky_data.c/.h y docs/preview_sky.png
Uso (raiz): python tools/export_md_sky.py
Dos bandas de 64 columnas (lo que mide el plano B, asi el desplazamiento da la vuelta solo): montanas nevadas a lo lejos (4 filas)
y nubes (2 filas). Pixeles de 2 de ancho como el modo 0 del CPC. Los colores van en los indices 2-13 de PAL1, que en esas pantallas
solo usa el cielo (en MODO MD el cielo del original queda en negro). El dibujo es procedural y con semilla fija: siempre sale igual.
"""
import numpy as np
from PIL import Image

W = 256                     # pixeles CPC (= 512 px de MD = 64 tiles)
MOUNT_H, CLOUD_H = 32, 16
# indices de PAL1 (2-13) y su color
SKY, M_FAR, M_DARK, M_LIT, M_SNOW, M_SNOW_SH, C_BODY, C_LIGHT, C_DARK, STAR = 2, 3, 4, 5, 6, 7, 8, 9, 10, 11
PAL = {SKY: (0, 0, 0), M_FAR: (36, 36, 73), M_DARK: (0, 0, 36), M_LIT: (36, 36, 73), M_SNOW: (182, 182, 219),
       M_SNOW_SH: (109, 109, 146), C_BODY: (36, 36, 73), C_LIGHT: (73, 73, 109), C_DARK: (0, 0, 36), STAR: (146, 146, 182)}
MD_LEVELS = np.array([0, 36, 73, 109, 146, 182, 219, 255])


def periodic_noise(rng, n, octaves):
    """Perfil periodico de longitud n (suma de senos con frecuencias enteras: el final empalma con el principio)."""
    x = np.arange(n) / n * 2 * np.pi
    out = np.zeros(n)
    for f, amp in octaves:
        out += amp * np.sin(f * x + rng.uniform(0, 2 * np.pi))
    return out


def mountains(rng):
    img = np.full((MOUNT_H, W), SKY, np.uint8)
    far = 14 + periodic_noise(rng, W, [(2, 4), (5, 3), (11, 1.5)])               # cordillera lejana, baja y suave
    near = 18 + periodic_noise(rng, W, [(3, 6), (7, 4), (13, 2.5), (23, 1.5)])    # picos delante
    near = near + 5 * np.abs(np.sin(np.arange(W) / W * 2 * np.pi * 9)) ** 3          # cimas mas puntiagudas
    far = np.clip(far, 4, MOUNT_H - 2).astype(int); near = np.clip(near, 6, MOUNT_H - 1).astype(int)
    for x in range(W):
        for y in range(MOUNT_H - far[x], MOUNT_H): img[y, x] = M_FAR
    for x in range(W):
        top = MOUNT_H - near[x]
        slope = near[(x + 1) % W] - near[x - 1]                                      # >0 sube hacia la derecha: ladera a la sombra
        for y in range(top, MOUNT_H):
            d = y - top
            if near[x] > 17 and d < 2 + (near[x] - 17) // 2:                         # nieve en las cimas altas
                img[y, x] = M_SNOW_SH if slope > 0 else M_SNOW
            else:
                img[y, x] = M_DARK if slope > 0 else M_LIT if d < 6 and (x + y) % 2 == 0 else M_DARK
    return img


def clouds(rng):
    img = np.full((CLOUD_H, W), SKY, np.uint8)
    for _ in range(6):
        cx, cw = rng.integers(0, W), rng.integers(24, 48)
        base = rng.integers(11, CLOUD_H - 1)
        for k in range(rng.integers(2, 4)):                                         # cada nube: 2-3 bultos
            bx = cx + rng.integers(-cw // 2, cw // 2); rw = rng.integers(8, 18); rh = rng.integers(4, 9)
            for x in range(bx - rw, bx + rw + 1):
                for y in range(base - rh, base + 1):
                    if ((x - bx) / rw) ** 2 + ((y - base) / rh) ** 2 <= 1:
                        img[y, x % W] = C_BODY
    out = img.copy()
    for y in range(CLOUD_H):
        for x in range(W):
            if img[y, x] != C_BODY: continue
            up = img[y - 1, x] if y else SKY
            dn = img[y + 1, x] if y < CLOUD_H - 1 else SKY
            lf, rt = img[y, x - 1], img[y, (x + 1) % W]
            if up == SKY: out[y, x] = C_LIGHT                                       # borde de arriba iluminado
            elif dn == SKY: out[y, x] = C_DARK
            elif (lf == SKY or rt == SKY) and (x + y) % 2: out[y, x] = SKY        # borde lateral tramado, como en el CPC
    return out


def stars(rng, img):
    for _ in range(10):
        x, y = rng.integers(0, W), rng.integers(0, 8)
        if img[y, x] == SKY: img[y, x] = STAR
    return img


def to_tiles(img, tiles, index):
    md = np.repeat(img, 2, axis=1)                    # pixeles dobles
    rows = []
    for ty in range(md.shape[0] // 8):
        row = []
        for tx in range(md.shape[1] // 8):
            t = md[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8]
            k = t.tobytes()
            if k not in index: index[k] = len(tiles); tiles.append(t)
            row.append(index[k])
        rows.append(row)
    return rows


def md_word(rgb):
    lv = [int(np.abs(MD_LEVELS - v).argmin()) for v in rgb]
    return (lv[2] << 9) | (lv[1] << 5) | (lv[0] << 1)


def main():
    rng = np.random.default_rng(1988)
    mnt = stars(rng, mountains(rng)); cld = clouds(rng)
    tiles, index = [], {}
    to_tiles(np.full((8, 4), SKY, np.uint8), tiles, index)          # tile 0 = cielo liso
    mrows = to_tiles(mnt, tiles, index); crows = to_tiles(cld, tiles, index)
    print("tiles del cielo:", len(tiles))
    pal16 = [(0, 0, 0)] * 16
    for k, v in PAL.items(): pal16[k] = v
    with open("ports/md/src/sky_data.h", "w") as f:
        f.write("#ifndef SKY_DATA_H\n#define SKY_DATA_H\n#include <genesis.h>\n// Generado por tools/export_md_sky.py\n"
                f"#define SKY_NTILES {len(tiles)}\n#define SKY_MOUNT_ROWS {len(mrows)}\n#define SKY_CLOUD_ROWS {len(crows)}\n"
                "extern const u32 sky_tiles[SKY_NTILES][8];\n"
                "extern const u16 sky_pal[16];                           // indices 2-13 (los demas no se usan)\n"
                "extern const u8 sky_mount[SKY_MOUNT_ROWS][64], sky_cloud[SKY_CLOUD_ROWS][64];   // tile de cada celda (0 = cielo liso)\n#endif\n")
    with open("ports/md/src/sky_data.c", "w") as f:
        f.write('// Generado por tools/export_md_sky.py\n#include "sky_data.h"\n')
        f.write("const u32 sky_tiles[SKY_NTILES][8] = {\n")
        for t in tiles: f.write("  {" + ",".join("0x" + "".join(f"{v:X}" for v in row) for row in t) + "},\n")
        f.write("};\nconst u16 sky_pal[16] = {" + ",".join(f"0x{md_word(c):04X}" for c in pal16) + "};\n")
        for name, rows in (("sky_mount", mrows), ("sky_cloud", crows)):
            f.write(f"const u8 {name}[{len(rows)}][64] = {{\n" + "".join("  {" + ",".join(map(str, r)) + "},\n" for r in rows) + "};\n")
    pv = np.vstack([cld, np.full((8, W), SKY, np.uint8), mnt])
    rgb = np.array(pal16, np.uint8)[np.repeat(pv, 2, axis=1)]
    Image.fromarray(rgb).resize((rgb.shape[1] * 2, rgb.shape[0] * 2), Image.NEAREST).save("docs/preview_sky.png")


if __name__ == "__main__":
    main()
