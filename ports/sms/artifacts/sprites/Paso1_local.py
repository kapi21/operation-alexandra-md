import numpy as np
import matplotlib.pyplot as plt
from matplotlib.colors import ListedColormap, BoundaryNorm
import os

# --- CONFIGURACIÓN ---
# ¡Aquí está la clave! Altura original del CPC
ALTURA_CPC = 12
ANCHO_BYTES = 6   # 12 pixels ancho

# Paleta simulada SMS
sms_palette_hex = [
    "#FF00FF", "#000000", "#0000AA", "#0000FF",
    "#555555", "#AAAAAA", "#FFFFFF", "#AA0000",
    "#FF0000", "#FFFF55", "#00AA00", "#55FF55",
    "#550055", "#CCAA00", "#00AAAA", "#55FFFF"
]

def decode_cpc_sprite(data, width_bytes):
    # Padding si el archivo no cuadra exacto
    rem = len(data) % width_bytes
    if rem: data += b'\x00' * (width_bytes - rem)

    arr = np.frombuffer(data, dtype=np.uint8)
    h = len(arr) // width_bytes
    img = np.zeros((h, width_bytes*2), dtype=int)
    for i, b in enumerate(arr):
        y, x = i // width_bytes, (i % width_bytes)*2
        # Mode 0 unshuffle
        img[y, x]   = ((b>>1)&1) + ((b>>5)&1)*2 + ((b>>3)&1)*4 + ((b>>7)&1)*8
        img[y, x+1] = ((b>>0)&1) + ((b>>4)&1)*2 + ((b>>2)&1)*4 + ((b>>6)&1)*8
    return img

def get_frames(data):
    img_full = decode_cpc_sprite(data, ANCHO_BYTES)
    # Cortar en bloques de 12 px de alto
    n_frames = img_full.shape[0] // ALTURA_CPC
    frames = []
    for i in range(n_frames):
        f = img_full[i*ALTURA_CPC : (i+1)*ALTURA_CPC, :]
        frames.append(f)
    return frames

# --- 1. CARGA Y CORRECCIÓN (MODIFICADO LOCAL) ---
# Rutas Hardcodeadas para entorno local
base_dir = r"d:\@MIS PROYECTOS\OPA_SMS"
path_top = os.path.join(base_dir, "operation-alexandra", "project", "Alexandre", "hero-sup-izq.bin")
path_bot = os.path.join(base_dir, "operation-alexandra", "project", "Alexandre", "hero-inf-der.bin")

if os.path.exists(path_top) and os.path.exists(path_bot):
    print(f"Cargando {path_top} y {path_bot}")
    with open(path_top, 'rb') as f: data_top = f.read()
    with open(path_bot, 'rb') as f: data_bot = f.read()

    frames_top = get_frames(data_top)
    frames_bot = get_frames(data_bot)

    # Aplicar FLIP y SHIFT a la parte superior
    frames_top_fixed = []
    for f in frames_top:
        f_flip = np.fliplr(f) # Espejo
        # f_shift = np.roll(f_flip, 0, axis=1) # Shift 0 (ajustar si necesario)
        frames_top_fixed.append(f_flip)

    # --- 2. VISUALIZADOR DE CATÁLOGO ---
    print(f"Detectados {len(frames_top_fixed)} cuerpos y {len(frames_bot)} piernas.")

    # Mostrar Tira Superior Numerada
    gallery_top = np.hstack([np.pad(f, ((1,1),(1,1))) for f in frames_top_fixed])
    # Mostrar Tira Inferior Numerada
    gallery_bot = np.hstack([np.pad(f, ((1,1),(1,1))) for f in frames_bot])

    cmap = ListedColormap(sms_palette_hex)
    norm = BoundaryNorm(range(17), cmap.N)

    # Plot
    fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(16, 6), facecolor='#202040')

    ax1.imshow(gallery_top, cmap=cmap, norm=norm, interpolation='nearest')
    ax1.set_title("PARTE SUPERIOR (Frames 0, 1, 2...)", color='white')
    ax1.axis('off')

    ax2.imshow(gallery_bot, cmap=cmap, norm=norm, interpolation='nearest')
    ax2.set_title("PARTE INFERIOR (Frames 0, 1, 2...)", color='white')
    ax2.axis('off')

    plt.tight_layout()
    output_png = "sprite_catalog.png"
    plt.savefig(output_png)
    print(f"Guardado catálogo en {output_png}")
    plt.show() # Intentar mostrar si es posible

    print("\n⬇️ AHORA CONFIGURA TU LISTA DE PAREJAS ABAJO ⬇️")

else:
    print(f"Error: No se encuentran los archivos en {path_top} o {path_bot}")
