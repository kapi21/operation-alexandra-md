#!/usr/bin/env python3
import sys
from pathlib import Path

def decode_mode0_byte(byte, scale_vertical=False):
    # Interleaved format (Standard CPC Mode 0)
    # Left Pixel: Bits 1,5,3,7 -> Values 8,4,2,1
    # Right Pixel: Bits 0,4,2,6 -> Values 8,4,2,1
    
    # Correct Bit Extraction according to "CPC Mode 0" standard doc:
    # Pen Bit 0 = Byte Bit 7
    # Pen Bit 1 = Byte Bit 3
    # Pen Bit 2 = Byte Bit 5
    # Pen Bit 3 = Byte Bit 1
    
    val_left = (
        ((byte >> 7) & 1) << 0 |
        ((byte >> 3) & 1) << 1 |
        ((byte >> 5) & 1) << 2 |
        ((byte >> 1) & 1) << 3
    )
    
    val_right = (
        ((byte >> 6) & 1) << 0 |
        ((byte >> 2) & 1) << 1 |
        ((byte >> 4) & 1) << 2 |
        ((byte >> 0) & 1) << 3
    )
    
    return val_left, val_right

def decode_mode0_user(byte):
    # User specified: Pixel 1: Bits 7, 3, 5, 1.
    # We assume this means Weight 8, 4, 2, 1.
    
    # Left Pixel:
    p1 = (
        ((byte >> 7) & 1) << 3 | # Bit 7 -> Weight 8
        ((byte >> 3) & 1) << 2 | # Bit 3 -> Weight 4
        ((byte >> 5) & 1) << 1 | # Bit 5 -> Weight 2
        ((byte >> 1) & 1) << 0   # Bit 1 -> Weight 1
    )
    
    # Right Pixel: Bits 6, 2, 4, 0
    p2 = (
        ((byte >> 6) & 1) << 3 | # Bit 6 -> Weight 8
        ((byte >> 2) & 1) << 2 | # Bit 2 -> Weight 4
        ((byte >> 4) & 1) << 1 | # Bit 4 -> Weight 2
        ((byte >> 0) & 1) << 0   # Bit 0 -> Weight 1
    )
    return p1, p2

def decode_packed_nibbles(byte):
    # Alternative format: Just high/low nibbles
    return (byte >> 4) & 0x0F, byte & 15

def decode_mode1_byte(byte):
    # CPC Mode 1: 4 pixels per byte (2 bits per pixel)
    # Ref: http://www.cpcwiki.eu/index.php/Video_modes
    # Pixel 0: Bits 7,3
    # Pixel 1: Bits 6,2
    # Pixel 2: Bits 5,1
    # Pixel 3: Bits 4,0
    
    # Weights? Typically Bit 7=Bit 1 of Index, Bit 3=Bit 0 of Index.
    # So Val = ((b>>7)&1)<<1 | ((b>>3)&1)
    
    p0 = (((byte >> 7) & 1) << 1) | ((byte >> 3) & 1)
    p1 = (((byte >> 6) & 1) << 1) | ((byte >> 2) & 1)
    p2 = (((byte >> 5) & 1) << 1) | ((byte >> 1) & 1)
    p3 = (((byte >> 4) & 1) << 1) | ((byte >> 0) & 1)
    
    return p0, p1, p2, p3

def render_ascii(data, width, height, mode="interleaved"):
    print(f"\nMode: {mode.upper()}")
    chars = " .:-=+*#%@" # 0-9 approx
    # For Mode 1 (4 colors), mapping: 0=Space, 1=., 2=*, 3=@
    chars_m1 = " .*@" 
    
    if mode == "mode1":
        bytes_per_line = width // 4 # 4 pixels per byte
    else:
        bytes_per_line = width // 2 # 2 pixels per byte
    
    for y in range(height):
        line_str = ""
        for x in range(bytes_per_line):
            idx = y * bytes_per_line + x
            if idx >= len(data): break
            b = data[idx]
            
            pixels = []
            if mode == "mode1":
                pixels = decode_mode1_byte(b) # Returns 4 pixels
            elif mode == "interleaved":
                pixels = decode_mode0_byte(b) # Returns 2 pixels
            elif mode == "user":
                pixels = decode_mode0_user(b)
            else:
                pixels = decode_packed_nibbles(b)
            
            for p in pixels:
                if mode == "mode1":
                     c = chars_m1[p % len(chars_m1)]
                else:
                     c = chars[p % len(chars)] if p else " "
                line_str += c
                
        print(f"{y:02d}: {line_str}")

def main():
    if len(sys.argv) < 2:
        print("Usage: debug_sprite_ascii.py <file.bin> [width_pixels]")
        return

    fpath = sys.argv[1]
    width = int(sys.argv[2]) if len(sys.argv) > 2 else 24
    with open(fpath, "rb") as f:
        data = f.read()

    # Hero sprite is 24x24
    # Calculate height based on file size and width
    # Mode 0: 2 pixels per byte.
    bytes_per_line = width // 2
    total_bytes = len(data)
    height = total_bytes // bytes_per_line
    if height == 0: height = 1
    
    frame_size = total_bytes # View whole file
    
    print(f"File: {fpath}")
    print(f"Size: {len(data)}")
    print(f"Assuming Width: {width}px ({bytes_per_line} bytes/line)")
    print(f"Calculated Height: {height}px")
    
    # Render frame 1
    frame1 = data[0:frame_size]
    
    print("\n--- Try 1: Standard CPC Mode 0 Interleaved ---")
    render_ascii(frame1, width, height, "interleaved")

    print("\n--- Try 2: Packed Nibbles ---")
    render_ascii(frame1, width, height, "packed")

    print("\n--- Try 3: CPC Mode 1 (4 pixels/byte) ---")
    render_ascii(frame1, width, height, "mode1")

    print("\n--- Try 4: User Permutation (7,3,5,1) ---")
    render_ascii(frame1, width, height, "user")

if __name__ == "__main__":
    main()
