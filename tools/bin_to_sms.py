#!/usr/bin/env python3
"""
Conversor de Sprites: Operation Alexandra (CPC → SMS)
Convierte sprites .bin del formato CPC Mode 0 a formato SMS 4bpp planar

Autor: Generado para proyecto de port CPC→SMS
Licencia: GPL v3 (compatible con el juego original)
"""

import sys
import os
import struct
from pathlib import Path
from typing import List, Tuple
from PIL import Image

# Paleta CPC Plus por defecto (16 colores)
# Formato: (R, G, B) en rango 0-255
# ... (imports remain)

CPC_PALETTE = [
    (0, 0, 0),          # 0: Negro
    (0, 0, 128),        # 1: Azul oscuro
    (0, 0, 255),        # 2: Azul
    (128, 0, 0),        # 3: Rojo oscuro
    (128, 0, 128),      # 4: Magenta oscuro
    (128, 0, 255),      # 5: Magenta
    (255, 0, 0),        # 6: Rojo
    (255, 0, 128),      # 7: Rosa
    (255, 0, 255),      # 8: Rosa brillante
    (0, 128, 0),        # 9: Verde oscuro
    (0, 128, 128),      # 10: Cian oscuro
    (0, 128, 255),      # 11: Azul cielo
    (128, 128, 0),      # 12: Amarillo oscuro
    (128, 128, 128),    # 13: Gris
    (128, 128, 255),    # 14: Azul claro
    (255, 255, 255),    # 15: Blanco
]

SMS_PALETTE = [
    0x00, 0x10, 0x30, 0x01, 0x11, 0x31, 0x03, 0x13,
    0x33, 0x04, 0x14, 0x34, 0x05, 0x15, 0x35, 0x3F,
]

class CPCSprite:
    """Representa un frame de sprite en formato CPC Mode 0"""
    
    def __init__(self, data: bytes, width: int = 16, height: int = 16, scale_vertical: bool = False):
        self.data = data
        self.width = width
        self.height = height
        self.scale_vertical = scale_vertical
        self.pixels = self._decode_mode0()
    
    def _decode_mode0(self) -> List[List[int]]:
        pixels = []
        bytes_per_line = self.width // 2
        
        for y in range(self.height):
            line = []
            offset = y * bytes_per_line
            
            for x in range(bytes_per_line):
                if offset + x >= len(self.data):
                    if self.scale_vertical:
                        line.extend([0, 0, 0, 0])
                    else:
                        line.extend([0, 0])
                    continue
                
                byte = self.data[offset + x]
                
                # Decodificar píxel izquierdo
                px_left = (
                    ((byte >> 7) & 1) << 0 |
                    ((byte >> 3) & 1) << 1 |
                    ((byte >> 5) & 1) << 2 |
                    ((byte >> 1) & 1) << 3
                )
                
                # Decodificar píxel derecho
                px_right = (
                    ((byte >> 6) & 1) << 0 |
                    ((byte >> 2) & 1) << 1 |
                    ((byte >> 4) & 1) << 2 |
                    ((byte >> 0) & 1) << 3
                )
                
                if self.scale_vertical:
                    line.extend([px_left, px_left, px_right, px_right])
                else:
                    line.extend([px_left, px_right])
            
            pixels.append(line)
        return pixels

    def get_image(self, palette: List[Tuple[int, int, int]] = CPC_PALETTE) -> Image.Image:
        effective_height = len(self.pixels)
        img = Image.new('RGB', (self.width, effective_height))
        for y in range(effective_height):
            for x in range(self.width):
                if y < len(self.pixels) and x < len(self.pixels[y]):
                    color_index = self.pixels[y][x]
                    if color_index < len(palette):
                        img.putpixel((x, y), palette[color_index])
        return img
    
    def to_sms_4bpp(self) -> bytes:
        sms_data = bytearray()
        effective_height = len(self.pixels)
        
        for tile_y in range(0, effective_height, 8):
            for tile_x in range(0, self.width, 8):
                for y in range(8):
                    actual_y = tile_y + y
                    if actual_y >= effective_height:
                        sms_data.extend([0, 0, 0, 0])
                        continue
                    
                    plane0 = 0
                    plane1 = 0
                    plane2 = 0
                    plane3 = 0
                    
                    for x in range(8):
                        actual_x = tile_x + x
                        pixel = 0
                        if actual_x < self.width and actual_y < len(self.pixels) and actual_x < len(self.pixels[actual_y]):
                            pixel = self.pixels[actual_y][actual_x]
                        
                        bit_pos = 7 - x
                        plane0 |= ((pixel & 0x01) >> 0) << bit_pos
                        plane1 |= ((pixel & 0x02) >> 1) << bit_pos
                        plane2 |= ((pixel & 0x04) >> 2) << bit_pos
                        plane3 |= ((pixel & 0x08) >> 3) << bit_pos
                    
                    sms_data.extend([plane0, plane1, plane2, plane3])
        return bytes(sms_data)

def detect_sprite_info(data: bytes) -> Tuple[int, int, int]:
    """Retorna (width, height, num_frames) basado en el tamaño"""
    size = len(data)
    
    # Tamaño bytes = width/2 * height * frames
    
    # Mapa de tamaños conocidos (byte_size -> (w, h, frames))
    # 64: 8x8 (32 bytes) * 2 frames = 64
    if size == 64: return (8, 8, 2)
    # 128: 16x8 (64 bytes) * 2 frames = 128
    if size == 128: return (16, 8, 2)
    # 144: 16x9 (72 bytes) * 2 frames = 144
    if size == 144: return (16, 9, 2)
    # 192: 16x12 (96 bytes) * 2 frames = 192
    if size == 192: return (16, 12, 2)
    # 256: 16x16 (128 bytes) * 2 frames = 256
    if size == 256: return (16, 16, 2)
    # 384: 16x24 (192 bytes) * 2 frames = 384
    if size == 384: return (16, 24, 2)
    # 864: 24x24 (288 bytes) * 3 frames = 864
    if size == 864: return (24, 24, 3)
    
    # Si no coincide, asumir 1 frame cuadrado y ver qué pasa
    # size = (dim*dim)/2 -> dim^2 = size*2 -> dim = sqrt(size*2)
    import math
    dim = int(math.sqrt(size * 2))
    if dim * dim // 2 == size:
        return (dim, dim, 1)
        
    return (16, 16, 1) # Fallback

def convert_bin_file(input_file: str, output_dir: str):
    input_path = Path(input_file)
    output_path = Path(output_dir)
    output_path.mkdir(parents=True, exist_ok=True)
    
    with open(input_file, 'rb') as f:
        data = f.read()
    
    width, height, frames = detect_sprite_info(data)
    bytes_per_frame = (width // 2) * height
    
    print(f"\n{'='*60}")
    print(f"  Convirtiendo: {input_path.name}")
    print(f"[+] Datos: {len(data)} bytes")
    print(f"[+] Detectado: {width}x{height} píxeles, {frames} frames")
    
    sprites = []
    for i in range(frames):
        start = i * bytes_per_frame
        end = start + bytes_per_frame
        frame_data = data[start:end]
        sprites.append(CPCSprite(frame_data, width, height))
    
    base_name = input_path.stem.replace('-', '_')
    
    # 1. Exportar Spritesheet PNG
    sheet_w = width * frames
    sheet_h = height
    # Opcional: apilar vertical si son muchos? Mejor horizontal para inspección simple
    # O vertical para ser "strip". Hagamos horizontal por ahora.
    img = Image.new('RGB', (sheet_w, sheet_h))
    for i, s in enumerate(sprites):
        frame_img = s.get_image()
        img.paste(frame_img, (i * width, 0))
    
    png_file = output_path / f"{input_path.stem}.png"
    img.save(png_file)
    print(f"[✓] PNG guardado: {png_file}")
    
    # 2. Exportar Header C
    c_file = output_path / f"{input_path.stem}.h"
    with open(c_file, 'w') as f:
        f.write(f"// Sprite: {base_name}\n")
        f.write(f"// Dim: {width}x{height}, Frames: {frames}\n")
        f.write(f"#define {base_name.upper()}_WIDTH  {width}\n")
        f.write(f"#define {base_name.upper()}_HEIGHT {height}\n")
        f.write(f"#define {base_name.upper()}_FRAMES {frames}\n")
        
        # Calcular tiles por frame
        # Nota: SMS trabaja con tiles de 8x8.
        tiles_w = (width + 7) // 8
        tiles_h = (height + 7) // 8
        tiles_per_frame = tiles_w * tiles_h
        f.write(f"#define {base_name.upper()}_TILES_PER_FRAME {tiles_per_frame}\n\n")
        
        # Datos
        f.write(f"const unsigned char {base_name}_data[] = {{\n")
        
        total_sms_data = bytearray()
        for idx, s in enumerate(sprites):
            sms_data = s.to_sms_4bpp()
            total_sms_data.extend(sms_data)
            
            f.write(f"    // Frame {idx}\n")
            for i in range(0, len(sms_data), 16):
                chunk = sms_data[i:i+16]
                hex_vals = ', '.join(f'0x{b:02X}' for b in chunk)
                f.write(f"    {hex_vals},\n")
        
        f.write("};\n\n")
        
        # Paleta
        f.write(f"const unsigned char {base_name}_palette[] = {{\n")
        f.write("    " + ', '.join(f'0x{c:02X}' for c in SMS_PALETTE))
        f.write("\n};\n")
    
    print(f"[✓] C Header guardado: {c_file}")

def main():
    if len(sys.argv) < 2:
        print("Uso: python bin_to_sms.py <archivo.bin> [output_dir]")
        sys.exit(1)
    
    input_files = sys.argv[1:-1] if len(sys.argv) > 2 else [sys.argv[1]]
    output_dir = sys.argv[-1] if len(sys.argv) > 2 and os.path.isdir(sys.argv[-1]) else "output"
    
    if len(sys.argv) > 2 and not os.path.isdir(sys.argv[-1]):
        input_files = sys.argv[1:]
        output_dir = "output"
        
    for inf in input_files:
        if os.path.exists(inf):
            try:
                convert_bin_file(inf, output_dir)
            except Exception as e:
                print(f"[x] Error en {inf}: {e}")

if __name__ == "__main__":
    main()

if __name__ == "__main__":
    main()
