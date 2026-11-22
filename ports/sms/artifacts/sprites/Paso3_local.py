import re
import numpy as np
import matplotlib.pyplot as plt
from matplotlib.colors import ListedColormap, BoundaryNorm
import os

# --- 1. CARGAR CÓDIGO GENERADO ---
base_dir = r"d:\@MIS PROYECTOS\OPA_SMS"
assets_path = os.path.join(base_dir, "src", "assets.c")

if not os.path.exists(assets_path):
    print(f"Error: {assets_path} no encontrado.")
    exit(1)

print(f"Leyendo {assets_path}...")
with open(assets_path, "r") as f:
    c_code = f.read()

# --- 2. DECODIFICADOR VDP ---
# Extraer valores hexadecimales del texto
hex_vals = [int(x, 16) for x in re.findall(r'0x[0-9A-Fa-f]+', c_code)]

print(f"Leídos {len(hex_vals)} bytes.")

# Paleta simulada
sms_palette_hex = [
    "#FF00FF", "#000000", "#0000AA", "#0000FF",
    "#555555", "#AAAAAA", "#FFFFFF", "#AA0000",
    "#FF0000", "#FFFF55", "#00AA00", "#55FF55",
    "#550055", "#CCAA00", "#00AAAA", "#55FFFF"
]

def decode_sms_tile(tile_bytes):
    # Un tile de SMS son 32 bytes (4 bytes por fila de 8 pixels)
    img = np.zeros((8, 8), dtype=int)
    for row in range(8):
        p0 = tile_bytes[row*4 + 0]
        p1 = tile_bytes[row*4 + 1]
        p2 = tile_bytes[row*4 + 2]
        p3 = tile_bytes[row*4 + 3]
        for col in range(8):
            bit_mask = 1 << (7 - col)
            val = 0
            if p0 & bit_mask: val |= 1
            if p1 & bit_mask: val |= 2
            if p2 & bit_mask: val |= 4
            if p3 & bit_mask: val |= 8
            img[row, col] = val
    return img

# --- 3. RECONSTRUCCIÓN (Sprite 16x32) ---
BYTES_PER_TILE = 32
TILES_PER_FRAME = 8 # 2 ancho * 4 alto = 8 tiles
num_frames = len(hex_vals) // (BYTES_PER_TILE * TILES_PER_FRAME)

print(f"Reconstruyendo {num_frames} frames de 16x32 (8 tiles cada uno)...")

frames_imgs = []

for f in range(num_frames):
    base_idx = f * (BYTES_PER_TILE * TILES_PER_FRAME)
    
    # Extraemos 8 tiles
    tiles = []
    for t in range(TILES_PER_FRAME):
        start = base_idx + (t * BYTES_PER_TILE)
        t_data = hex_vals[start : start + BYTES_PER_TILE]
        # Padding safety
        if len(t_data) < BYTES_PER_TILE:
             t_data += [0] * (BYTES_PER_TILE - len(t_data))
        tiles.append(decode_sms_tile(t_data))

    # Montamos el frame 16x32 (Orden lineal definido en Assets.c)
    # Fila 0: Tile 0, Tile 1
    row0 = np.hstack((tiles[0], tiles[1]))
    # Fila 1: Tile 2, Tile 3
    row1 = np.hstack((tiles[2], tiles[3]))
    # Fila 2: Tile 4, Tile 5
    row2 = np.hstack((tiles[4], tiles[5]))
    # Fila 3: Tile 6, Tile 7
    row3 = np.hstack((tiles[6], tiles[7]))

    full_frame = np.vstack((row0, row1, row2, row3))
    frames_imgs.append(full_frame)

# --- 4. VISUALIZACIÓN FINAL ---
# Padding entre frames para la galería
gallery = np.hstack([np.pad(fr, ((0,0),(2,2)), constant_values=0) for fr in frames_imgs])
cmap = ListedColormap(sms_palette_hex)
norm = BoundaryNorm(range(17), cmap.N)

plt.figure(figsize=(18, 5), facecolor='#202040')
plt.imshow(gallery, cmap=cmap, norm=norm, interpolation='nearest')
plt.title(f"SPRITE FINAL COMPLETO: {num_frames} FRAMES (Simulación SMS)", color='white', fontsize=14)
plt.axis('off')
plt.tight_layout()

output_png = "sprite_final_check.png"
plt.savefig(output_png)
print(f"Guardado {output_png}")
