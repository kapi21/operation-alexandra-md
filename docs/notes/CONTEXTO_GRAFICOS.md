# 🎨 Protocolo de Ingeniería Inversa Gráfica: Operation Alexandra (CPC to SMS)

## 1. Especificaciones de Origen (Amstrad CPC)
Los gráficos originales ("raw binaries") tienen un formato no estándar optimizado para Z80.
* **Formato de Píxel:** Amstrad CPC Mode 0 (Bits entrelazados/interleaved).
* **Dimensiones del Héroe:**
    * **Ancho:** 6 bytes = 12 píxeles.
    * **Alto:** 12 líneas (píxeles) por frame de animación.
* **Estructura de Archivos:**
    * Los sprites están divididos en dos archivos: Parte Superior (`sup-izq`) y Parte Inferior (`inf-der`).
    * **Mirroring:** La parte superior está invertida horizontalmente (mirando a la izquierda) respecto a la inferior (mirando a la derecha).

## 2. Especificaciones de Destino (Sega Master System)
* **Formato:** 4bpp Planar (Tiles de 8x8).
* **Meta-Sprite Objetivo:**
    * Ancho: 16 píxeles (rellenamos los 12px originales con 4px transparentes).
    * Alto: 32 píxeles (unimos cuerpo+piernas = 24px, y rellenamos hasta 32px para alinear con tiles).
* **Paleta:** Usamos una paleta de 16 colores "Industrial/Fría" (Índice 0 = Transparente).

## 3. Script de Conversión (Python)
Este script toma los binarios crudos, corrige el mirroring, corta los frames a 12px, los une y genera el array C compatible con DevKitSMS.

```python
import numpy as np

# CONFIGURACIÓN
ALTURA_CPC = 12   # Altura real del gráfico en memoria CPC
ANCHO_BYTES = 6   # 12 píxeles de ancho

def decode_cpc_sprite(data, width_bytes):
    # Relleno de seguridad
    rem = len(data) % width_bytes
    if rem: data += b'\x00' * (width_bytes - rem)
    arr = np.frombuffer(data, dtype=np.uint8)
    h = len(arr) // width_bytes
    img = np.zeros((h, width_bytes*2), dtype=int)
    for i, b in enumerate(arr):
        y, x = i // width_bytes, (i % width_bytes)*2
        # CPC Mode 0 Unshuffling (Bit manipulation)
        img[y, x]   = ((b>>1)&1) + ((b>>5)&1)*2 + ((b>>3)&1)*4 + ((b>>7)&1)*8
        img[y, x+1] = ((b>>0)&1) + ((b>>4)&1)*2 + ((b>>2)&1)*4 + ((b>>6)&1)*8
    return img

def generate_alexandra_c(file_top, file_bot, parejas):
    # 1. Cargar y decodificar
    with open(file_top, 'rb') as f: data_t = f.read()
    with open(file_bot, 'rb') as f: data_b = f.read()
    
    img_full_t = decode_cpc_sprite(data_t, ANCHO_BYTES)
    img_full_b = decode_cpc_sprite(data_b, ANCHO_BYTES)
    
    # 2. Cortar en frames de 12px
    frames_t = [img_full_t[i*ALTURA_CPC:(i+1)*ALTURA_CPC, :] for i in range(img_full_t.shape[0]//ALTURA_CPC)]
    frames_b = [img_full_b[i*ALTURA_CPC:(i+1)*ALTURA_CPC, :] for i in range(img_full_b.shape[0]//ALTURA_CPC)]
    
    print("const unsigned char alexandra_tiles[] = {")
    total_tiles = 0
    
    for idx_t, idx_b in parejas:
        # Corregir Mirroring en Top
        ft = np.fliplr(frames_t[idx_t])
        fb = frames_b[idx_b]
        
        # Unir (12+12 = 24px alto)
        combined = np.vstack((ft, fb))
        
        # Padding Horizontal (12 -> 16px) y Vertical (24 -> 32px)
        h, w = combined.shape
        padded = np.pad(combined, ((0, 32-h), (0, 16-w)), 'constant')
        
        # Exportar a formato SMS (Planar)
        print(f"    // Frame Top:{idx_t} Bot:{idx_b}")
        for y in range(0, 32, 8):
            for x in range(0, 16, 8):
                tile = padded[y:y+8, x:x+8]
                hex_str = ""
                for row in tile:
                    p0, p1, p2, p3 = 0, 0, 0, 0
                    for bit_idx, px in enumerate(row):
                        mask = 1 << (7 - bit_idx)
                        if px & 1: p0 |= mask
                        if px & 2: p1 |= mask
                        if px & 4: p2 |= mask
                        if px & 8: p3 |= mask
                    hex_str += f"0x{p0:02X},0x{p1:02X},0x{p2:02X},0x{p3:02X},"
                print(f"    {hex_str}")
                total_tiles += 1
                
    print("};")
    print(f"#define ALEX_NUM_TILES {total_tiles}")

# LISTA DE PAREJAS CONFIRMADA (Top_Index, Bot_Index)
PAREJAS_ALEXANDRA = [
    (0, 0), (1, 1), (2, 2), (3, 3), (4, 4), (5, 5), 
    (6, 6), (7, 7), (8, 8), (9, 9), (10, 10), (11, 11)
]

# Para ejecutar: generate_alexandra_c('hero-sup-izq.bin', 'hero-inf-der.bin', PAREJAS_ALEXANDRA)


4. Implementación en C (DevKitSMS)
El sprite generado ocupa 32 píxeles de alto (4 tiles). Para dibujarlo eficientemente usamos SMS_addSprite


// Dibuja a Alexandra en (x,y) usando el frame 'f'
// tile_base: Índice en VRAM donde cargamos 'alexandra_tiles'
void draw_alexandra(int x, int y, int f, int tile_base) {
    // Cada frame son 8 tiles (2 ancho x 4 alto)
    // El formato exportado es lineal: (0,0), (0,8), (8,0), (8,8)...
    // OJO: Ajustar según el orden de exportación final.
    
    int t = tile_base + (f * 8);
    
    // Parte Superior (16x16)
    SMS_addSprite(x, y, t);
    SMS_addSprite(x+8, y, t+1);
    
    // Parte Inferior (16x16)
    SMS_addSprite(x, y+16, t+4);
    SMS_addSprite(x+8, y+16, t+5);
}

# ... (El código anterior del Héroe se queda igual) ...

# ==========================================
#  NUEVO: CONVERTIDOR PARA SPRITES SIMPLES
# ==========================================
def generate_simple_c(filename, width_bytes, height_px=16, label_name="sprite"):
    with open(filename, 'rb') as f: data = f.read()
    
    # 1. Decodificar (CPC Mode 0)
    img_full = decode_cpc_sprite(data, width_bytes)
    
    # 2. Calcular frames
    n_frames = img_full.shape[0] // height_px
    print(f"/* ASSET: {label_name.upper()} ({n_frames} frames, {width_bytes*2}x{height_px} px) */")
    print(f"const unsigned char {label_name}_tiles[] = {{")
    
    total_tiles = 0
    for f in range(n_frames):
        # Cortar frame
        frame = img_full[f*height_px : (f+1)*height_px, :]
        
        # Padding para SMS (Debe ser múltiplo de 8)
        # Ancho: Si es 8px (4 bytes) o 16px (8 bytes) ya es múltiplo.
        # Si es 12px (6 bytes), rellenamos a 16px.
        h, w = frame.shape
        target_w = ((w - 1) // 8 + 1) * 8 # Redondear al siguiente múltiplo de 8
        target_h = ((h - 1) // 8 + 1) * 8
        
        padded = np.pad(frame, ((0, target_h-h), (0, target_w-w)), 'constant')
        
        print(f"    // Frame {f}")
        # Exportar
        for y in range(0, target_h, 8):
            for x in range(0, target_w, 8):
                tile = padded[y:y+8, x:x+8]
                hex_str = ""
                for row in tile:
                    p0,p1,p2,p3 = 0,0,0,0
                    for bit_idx, px in enumerate(row):
                        mask = 1 << (7 - bit_idx)
                        if px&1: p0|=mask; 
                        if px&2: p1|=mask; 
                        if px&4: p2|=mask; 
                        if px&8: p3|=mask
                    hex_str += f"0x{p0:02X},0x{p1:02X},0x{p2:02X},0x{p3:02X},"
                print(f"    {hex_str}")
                total_tiles += 1
                
    print("};")
    print(f"#define {label_name.upper()}_NUM_TILES {total_tiles}")

# ----------------------------------------
# CONFIGURACIÓN DE ENEMIGOS (Ejemplos)
# ----------------------------------------
# Almeja/Pulpo: Suelen ser 4 bytes (8 px) x 16 px
# generate_simple_c('almeja.bin', width_bytes=4, height_px=16, label_name="almeja")
# generate_simple_c('boss.bin', width_bytes=8, height_px=16, label_name="boss")







