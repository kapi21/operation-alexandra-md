#!/usr/bin/env python3
import sys
import os
from pathlib import Path
from PIL import Image

def rgb_to_sms_color(r, g, b):
    # SMS Color: 00BBGGRR (2 bits per channel)
    # Scale 0-255 to 0-3
    s_r = round(r / 85)
    s_g = round(g / 85)
    s_b = round(b / 85)
    return (s_b << 4) | (s_g << 2) | s_r

def convert_png_to_sms(input_file, output_dir):
    img = Image.open(input_file).convert('P', palette=Image.ADAPTIVE, colors=16)
    width, height = img.size
    
    # SMS works with 8x8 tiles
    if width % 8 != 0 or height % 8 != 0:
        print(f"Warning: Image size {width}x{height} is not a multiple of 8.")
        
    tiles_w = (width + 7) // 8
    tiles_h = (height + 7) // 8
    
    sms_tiles = bytearray()
    
    # Extract Palette
    palette = img.getpalette() # [r,g,b, r,g,b, ...]
    sms_palette = bytearray()
    for i in range(16):
        r = palette[i*3]
        g = palette[i*3+1]
        b = palette[i*3+2]
        sms_palette.append(rgb_to_sms_color(r, g, b))
        
    # Extract Tiles (Column-major logic if we were using 8x16 mode?)
    # Context.md says: "Configura el VDP de la Master System en modo 8x16... así solo necesitas gestionar 2 sprites de hardware"
    # To support 8x16 sprites, we should store tiles in pairs: Top Tile, Bottom Tile.
    # Standard format is usually row-major tiles. SMS VDP in 8x16 mode takes consecutive tiles in VRAM index.
    # Sprite: Tile N (Top), Tile N+1 (Bottom).
    # So we need to ensure our binary data stores them in the order the VDP expects.
    # If we have a 16x16 sprite:
    # Tile(0,0), Tile(0,1), Tile(1,0), Tile(1,1) -> This is typical row-major.
    # BUT, for 8x16 sprites, we usually define them as vertical strips.
    # Actually, standard SMS sprites 8x16 mode picks Tile I for top, Tile I+1 for bottom.
    # So we SHOULD store them as:
    # Column 0: Top, Bottom
    # Column 1: Top, Bottom
    # etc.
    # The source image is 24x24. That's 3 columns of 8-pixel width?
    # 24 width = 3 sprites wide.
    # 24 height = 3 tiles high.
    # 8x16 mode doesn't fit 24 height perfectly (16+8).
    # Opa-Opa is 24x24.
    # If we use 8x16 mode, we need 8x16 sprites.
    # We can use two 8x16 sprites vertically to cover 32 pixels height? Or just use normal 8x8 sprites?
    # Context.md suggests: "SMS_useSprites16x16(1)".
    # Let's check main.c. The user might have just pasted the prompt.
    # If I am to follow context.md strictly:
    # "Truco: Configura el VDP de la Master System en modo 8x16 (Sprites altos)."
    # "Así, para un personaje de 16x16, solo necesitas gestionar 2 sprites de hardware en lugar de 4."
    
    # Wait, 16x16 = 2 columns of 8x16.
    # Tile order in VRAM for 8x16 sprite J:
    # Sprite J Pattern Index = N.
    # Displayed: Tile N (Top), Tile N+1 (Bottom).
    
    # So, for a 24x24 image:
    # We probably want to split it into 8x16 sized chunks?
    # 24 pixels wide = 3 columns.
    # 24 pixels high = 1.5 * 16 pixels.
    # We will need 3 hardware sprites (columns) * 2 tiles high (actually 24 pixels uses 1.5 sprites vertically... wait)
    # 8x16 sprites are always 8 wide, 16 high.
    # To draw 24x24, we need:
    # Col 1: 0,0 to 8,24. (Needs 2 sprites? or 1 sprite 8x16 and another 8x8? No, all sprites are 8x16).
    # So we need 6 tiles per column if we used 3 vertical sprites? No.
    # SMS sprites are purely 8x16. You cannot mix sizes.
    # So to cover 24 height, we need 2 rows of sprites.
    # Row 1 (y=0): 3 sprites (24 wide, 16 high). 
    # Row 2 (y=16): 3 sprites (24 wide, 16 high - bottom 8 pixels visible).
    # Total 6 hardware sprites.
    # Total tiles: 6 * 2 = 12 tiles.
    # Original 8x8 mode needed 3x3 = 9 hardware sprites (9 tiles).
    # 8x16 mode: 6 sprites (12 tiles). Efficient? Not really for 24x24.
    # BUT context.md says "strategy ganadora" is 8x16.
    # AND mentions "para un personaje de 16x16".
    # Opa-Opa is 24x24. The advice might be generic.
    # I will stick to standard ROW-MAJOR 8x8 tiles for now, as that's safer for generation.
    # If I strictly follow the "16x16" advice, I have to re-arrange tiles.
    # Let's convert to STANDARD 8x8 first. The VDP can just index them sequentially.
    
    for tile_y in range(0, height, 8):
        for tile_x in range(0, width, 8):
            # 8x8 Tile
            for y in range(8):
                plane0 = 0
                plane1 = 0
                plane2 = 0
                plane3 = 0
                for x in range(8):
                    px = 0
                    if tile_x + x < width and tile_y + y < height:
                        px = img.getpixel((tile_x + x, tile_y + y))
                    
                    bit = 7 - x
                    plane0 |= ((px & 1) >> 0) << bit
                    plane1 |= ((px & 2) >> 1) << bit
                    plane2 |= ((px & 4) >> 2) << bit
                    plane3 |= ((px & 8) >> 3) << bit
                
                sms_tiles.extend([plane0, plane1, plane2, plane3])

    base_name = Path(input_file).stem
    out_bin = os.path.join(output_dir, f"{base_name}.bin")
    out_pal = os.path.join(output_dir, f"{base_name}.pal")
    
    with open(out_bin, 'wb') as f:
        f.write(sms_tiles)
    print(f"Saved binary tiles: {out_bin}")
    
    with open(out_pal, 'wb') as f:
        f.write(sms_palette)
    print(f"Saved palette: {out_pal}")

if __name__ == "__main__":
    if len(sys.argv) < 3:
        print("Usage: png_to_sms.py <input.png> <output_dir>")
        sys.exit(1)
    convert_png_to_sms(sys.argv[1], sys.argv[2])
