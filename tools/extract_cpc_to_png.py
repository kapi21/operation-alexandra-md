#!/usr/bin/env python3
import sys
import os
from pathlib import Path
from PIL import Image

# Palette CPC Plus (Approximate)
CPC_PALETTE = [
    (0, 0, 0),          # 0: Black
    (0, 0, 128),        # 1: Dark Blue
    (0, 0, 255),        # 2: Blue
    (128, 0, 0),        # 3: Dark Red
    (128, 0, 128),      # 4: Dark Magenta
    (128, 0, 255),      # 5: Magenta
    (255, 0, 0),        # 6: Red
    (255, 0, 128),      # 7: Pink
    (255, 0, 255),      # 8: Bright Pink
    (0, 128, 0),        # 9: Dark Green
    (0, 128, 128),      # 10: Dark Cyan
    (0, 128, 255),      # 11: Sky Blue
    (128, 128, 0),      # 12: Dark Yellow
    (128, 128, 128),    # 13: Gray
    (128, 128, 255),    # 14: Light Blue
    (255, 255, 255),    # 15: White
]

def decode_mode0_pixel_left(byte):
    # Pen Bit 0 = Byte Bit 7
    # Pen Bit 1 = Byte Bit 3
    # Pen Bit 2 = Byte Bit 5
    # Pen Bit 3 = Byte Bit 1
    return (
        ((byte >> 7) & 1) << 0 |
        ((byte >> 3) & 1) << 1 |
        ((byte >> 5) & 1) << 2 |
        ((byte >> 1) & 1) << 3
    )

def decode_mode0_pixel_right(byte):
    # Pen Bit 0 = Byte Bit 6
    # Pen Bit 1 = Byte Bit 2
    # Pen Bit 2 = Byte Bit 4
    # Pen Bit 3 = Byte Bit 0
    return (
        ((byte >> 6) & 1) << 0 |
        ((byte >> 2) & 1) << 1 |
        ((byte >> 4) & 1) << 2 |
        ((byte >> 0) & 1) << 3
    )

def extract_png(input_path, output_dir):
    with open(input_path, 'rb') as f:
        data = f.read()

    # Determine dimensions based on file size (Hero sprite specific logic for now)
    # 864 bytes / 3 frames = 288 bytes per frame.
    # 24x24 pixels:
    # Mode 0: 2 pixels per byte.
    # Stride = 24 / 2 = 12 bytes per line.
    # Height = 24 lines.
    # Frame size = 12 * 24 = 288 bytes. Correct.
    
    width = 24
    height = 24
    num_frames = 3
    
    bytes_per_line = width // 2
    bytes_per_frame = bytes_per_line * height
    
    if len(data) != bytes_per_frame * num_frames:
        print(f"Warning: File size {len(data)} does not match expected size for 3 frames of 24x24 ({bytes_per_frame * num_frames})")

    base_name = Path(input_path).stem

    for frame_idx in range(num_frames):
        img = Image.new('P', (width, height))
        # Initial palette setup (just to have something, usually indices are enough)
        # PIL 'P' mode expects flattened list [r,g,b, r,g,b, ...]
        flat_palette = []
        for r,g,b in CPC_PALETTE:
            flat_palette.extend([r,g,b])
        # Pad palette to 256 colors
        flat_palette.extend([0]*3*(256-16))
        img.putpalette(flat_palette)

        pixels = []
        frame_offset = frame_idx * bytes_per_frame
        
        for y in range(height):
            for x_byte in range(bytes_per_line):
                byte_idx = frame_offset + (y * bytes_per_line) + x_byte
                if byte_idx >= len(data):
                    b = 0
                else:
                    b = data[byte_idx]
                
                p1 = decode_mode0_pixel_left(b)
                p2 = decode_mode0_pixel_right(b)
                
                # Pixels in image
                img.putpixel((x_byte * 2, y), p1)
                img.putpixel((x_byte * 2 + 1, y), p2)

        out_name = f"{base_name}_frame{frame_idx}.png"
        out_path = os.path.join(output_dir, out_name)
        img.save(out_path)
        print(f"Saved {out_path}")

if __name__ == "__main__":
    if len(sys.argv) < 3:
        print("Usage: extract_cpc_to_png.py <input.bin> <output_dir>")
        sys.exit(1)
        
    extract_png(sys.argv[1], sys.argv[2])
