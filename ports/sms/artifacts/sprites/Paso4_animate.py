import re
import numpy as np
from PIL import Image, ImageDraw
import os

# --- CONFIGURACIÓN ---
base_dir = r"d:\@MIS PROYECTOS\OPA_SMS"
assets_path = os.path.join(base_dir, "src", "assets.c")
output_gif = os.path.join(base_dir, "alexandra_anim.gif")

# Paleta simulada SMS (RGB)
sms_palette = [
    (255, 0, 255), (0, 0, 0), (0, 0, 170), (0, 0, 255),
    (85, 85, 85), (170, 170, 170), (255, 255, 255), (170, 0, 0),
    (255, 0, 0), (255, 255, 85), (0, 170, 0), (85, 255, 85),
    (85, 0, 85), (204, 170, 0), (0, 170, 170), (85, 255, 255)
]

def decode_sms_tile(tile_bytes):
    img = np.zeros((8, 8), dtype=np.uint8)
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

def get_frames_from_c(file_path):
    if not os.path.exists(file_path):
        print(f"Error: {file_path} not found.")
        return []

    with open(file_path, "r") as f:
        c_code = f.read()

    hex_vals = [int(x, 16) for x in re.findall(r'0x[0-9A-Fa-f]+', c_code)]
    
    BYTES_PER_TILE = 32
    TILES_PER_FRAME = 8
    num_frames = len(hex_vals) // (BYTES_PER_TILE * TILES_PER_FRAME)
    
    frames = []
    for f in range(num_frames):
        base_idx = f * (BYTES_PER_TILE * TILES_PER_FRAME)
        tiles = []
        for t in range(TILES_PER_FRAME):
            start = base_idx + (t * BYTES_PER_TILE)
            t_data = hex_vals[start : start + BYTES_PER_TILE]
            if len(t_data) < BYTES_PER_TILE:
                t_data += [0] * (BYTES_PER_TILE - len(t_data))
            tiles.append(decode_sms_tile(t_data))
        
        # Assemble 16x32 frame (2x4 tiles)
        # Row 0
        r0 = np.hstack((tiles[0], tiles[1]))
        r1 = np.hstack((tiles[2], tiles[3]))
        r2 = np.hstack((tiles[4], tiles[5]))
        r3 = np.hstack((tiles[6], tiles[7]))
        full = np.vstack((r0, r1, r2, r3))
        frames.append(full)
        
    return frames

def create_gif(frames, output_path, scale=4):
    pil_images = []
    print(f"Generando GIF de {len(frames)} frames...")
    
    for i, fr in enumerate(frames):
        h, w = fr.shape
        # Create RGB image
        img = Image.new('RGB', (w, h))
        pixels = img.load()
        for y in range(h):
            for x in range(w):
                color_idx = fr[y, x]
                if color_idx < len(sms_palette):
                    pixels[x, y] = sms_palette[color_idx]
                else:
                    pixels[x, y] = (0, 0, 0)
        
        # Scale up
        img = img.resize((w*scale, h*scale), Image.NEAREST)
        
        # Add frame number text
        d = ImageDraw.Draw(img)
        d.text((2, 2), str(i), fill=(255, 255, 255))
        
        pil_images.append(img)
        
    if pil_images:
        pil_images[0].save(
            output_path,
            save_all=True,
            append_images=pil_images[1:],
            duration=200, # 200ms per frame
            loop=0
        )
        print(f"GIF guardado en: {output_path}")
    else:
        print("No se generaron frames.")

if __name__ == "__main__":
    frames = get_frames_from_c(assets_path)
    create_gif(frames, output_gif)
