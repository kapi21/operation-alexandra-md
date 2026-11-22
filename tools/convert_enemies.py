import os
import numpy as np

# CONFIGURATION
INPUT_DIR = "d:/@MIS PROYECTOS/OPA_SMS/operation-alexandra/project/Alexandre/"
OUTPUT_C = "d:/@MIS PROYECTOS/OPA_SMS/src/assets_enemies.c"
OUTPUT_H = "d:/@MIS PROYECTOS/OPA_SMS/src/assets_enemies.h"

# SPRITE DEFINITIONS
# Format: "Name": { type, width_bytes, height_slice, frames (optional/calc) }
# Compound: height_slice is for ONE half (e.g. 12 for 12+12=24 total)
# Simple: height_slice is full height (usually 16)
SPRITES = {
    "pulpo":  {"type": "compound", "width": 4, "slice": 12, "files": ["pulpo-arr.bin", "pulpo-aba.bin"]},
    "boss":   {"type": "compound", "width": 6, "slice": 12, "files": ["boss_sup.bin", "boss_inf.bin"]},
    
    "almeja":     {"type": "simple", "width": 4, "slice": 16, "file": "almeja.bin"},
    "planta":     {"type": "simple", "width": 4, "slice": 16, "file": "planta.bin"},
    "rana":       {"type": "simple", "width": 4, "slice": 16, "file": "rana.bin"},
    "disparador": {"type": "simple", "width": 4, "slice": 16, "file": "disparador.bin"},
    "babosa":     {"type": "simple", "width": 4, "slice": 16, "file": "babosa.bin"},
    "bombona":    {"type": "simple", "width": 4, "slice": 16, "file": "bombona.bin"},
    "torreta":    {"type": "simple", "width": 4, "slice": 16, "file": "torreta.bin"},
    "explosion":  {"type": "simple", "width": 4, "slice": 16, "file": "explosion.bin"},
    "explosion8": {"type": "simple", "width": 4, "slice": 16, "file": "explosion8.bin"},
    "balas":      {"type": "simple", "width": 2, "slice": 8,  "file": "balas.bin"} # Guessing 4px x 8px?
}

def decode_cpc_sprite(data, width_bytes):
    # Padding if needed
    rem = len(data) % width_bytes
    if rem: data += b'\x00' * (width_bytes - rem)
    
    arr = np.frombuffer(data, dtype=np.uint8)
    h = len(arr) // width_bytes
    img = np.zeros((h, width_bytes*2), dtype=int)
    
    for i, b in enumerate(arr):
        y, x = i // width_bytes, (i % width_bytes)*2
        # CPC Mode 0 Unshuffling
        img[y, x]   = ((b>>1)&1) + ((b>>5)&1)*2 + ((b>>3)&1)*4 + ((b>>7)&1)*8
        img[y, x+1] = ((b>>0)&1) + ((b>>4)&1)*2 + ((b>>2)&1)*4 + ((b>>6)&1)*8
    return img

def to_sms_tiles(image_np):
    # Pad to multiple of 8
    h, w = image_np.shape
    pad_h = (8 - h % 8) % 8
    pad_w = (8 - w % 8) % 8
    
    padded = np.pad(image_np, ((0, pad_h), (0, pad_w)), 'constant')
    new_h, new_w = padded.shape
    
    tiles_hex = []
    
    # Extract 8x8 tiles
    for y in range(0, new_h, 8):
        for x in range(0, new_w, 8):
            tile = padded[y:y+8, x:x+8]
            # Convert to planar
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
            tiles_hex.append(hex_str)
            
    return tiles_hex, (new_w//8, new_h//8) # Width/Height in tiles

def main():
    c_content = '#include "assets_enemies.h"\n\n'
    h_content = '#ifndef ASSETS_ENEMIES_H\n#define ASSETS_ENEMIES_H\n\n'
    
    for name, props in SPRITES.items():
        print(f"Processing {name}...")
        
        if props["type"] == "compound":
            path_top = os.path.join(INPUT_DIR, props["files"][0])
            path_bot = os.path.join(INPUT_DIR, props["files"][1])
            
            if not os.path.exists(path_top):
                print(f"Skipping {name}: {path_top} not found")
                continue
                
            with open(path_top, 'rb') as f: data_t = f.read()
            with open(path_bot, 'rb') as f: data_b = f.read()
            
            img_t = decode_cpc_sprite(data_t, props["width"])
            img_b = decode_cpc_sprite(data_b, props["width"])
            
            # Count frames
            slice_h = props["slice"]
            n_frames = img_t.shape[0] // slice_h
            
            all_tiles = []
            
            for f in range(n_frames):
                # Extract slices
                ft = img_t[f*slice_h : (f+1)*slice_h, :]
                fb = img_b[f*slice_h : (f+1)*slice_h, :]
                
                # Mirror Top (as per doc)
                ft = np.fliplr(ft)
                
                # Combine
                combined = np.vstack((ft, fb))
                
                # Convert
                tiles, dim = to_sms_tiles(combined)
                all_tiles.extend(tiles)
                
            c_content += f"// {name.upper()}: {n_frames} frames, {dim[0]}x{dim[1]} tiles\n"
            c_content += f"const unsigned char {name}_tiles[] = {{\n"
            for t in all_tiles:
                c_content += f"    {t}\n"
            c_content += "};\n"
            c_content += f"const unsigned int {name}_tiles_size = sizeof({name}_tiles);\n\n"
            
            h_content += f"extern const unsigned char {name}_tiles[];\n"
            h_content += f"extern const unsigned int {name}_tiles_size;\n"
            h_content += f"#define {name.upper()}_FRAMES {n_frames}\n"
            h_content += f"#define {name.upper()}_W_TILES {dim[0]}\n"
            h_content += f"#define {name.upper()}_H_TILES {dim[1]}\n\n"

        elif props["type"] == "simple":
            path = os.path.join(INPUT_DIR, props["file"])
            if not os.path.exists(path):
                print(f"Skipping {name}: {path} not found")
                continue
                
            with open(path, 'rb') as f: data = f.read()
            img = decode_cpc_sprite(data, props["width"])
            
            slice_h = props["slice"]
            n_frames = img.shape[0] // slice_h
            
            all_tiles = []
            final_dim = (0,0)
            
            for f in range(n_frames):
                frame = img[f*slice_h : (f+1)*slice_h, :]
                tiles, dim = to_sms_tiles(frame)
                all_tiles.extend(tiles)
                final_dim = dim
            
            c_content += f"// {name.upper()}: {n_frames} frames, {final_dim[0]}x{final_dim[1]} tiles\n"
            c_content += f"const unsigned char {name}_tiles[] = {{\n"
            for t in all_tiles:
                c_content += f"    {t}\n"
            c_content += "};\n"
            c_content += f"const unsigned int {name}_tiles_size = sizeof({name}_tiles);\n\n"

            h_content += f"extern const unsigned char {name}_tiles[];\n"
            h_content += f"extern const unsigned int {name}_tiles_size;\n"
            h_content += f"#define {name.upper()}_FRAMES {n_frames}\n"
            h_content += f"#define {name.upper()}_W_TILES {final_dim[0]}\n"
            h_content += f"#define {name.upper()}_H_TILES {final_dim[1]}\n\n"

    h_content += "#endif\n"
    
    with open(OUTPUT_C, 'w') as f: f.write(c_content)
    with open(OUTPUT_H, 'w') as f: f.write(h_content)
    print("Done!")

if __name__ == "__main__":
    main()
