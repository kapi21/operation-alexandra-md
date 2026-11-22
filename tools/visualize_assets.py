import re
import numpy as np
from PIL import Image
import os

def parse_c_array(filepath):
    with open(filepath, 'r') as f:
        content = f.read()
    
    # Extract content inside braces
    match = re.search(r'const unsigned char alexandra_tiles\[\] = \{(.*?)\};', content, re.DOTALL)
    if not match:
        print("Could not find array")
        return []
    
    # Clean and parse hex values
    hex_data = match.group(1).replace('\n', '').replace(' ', '').replace('//', '')
    # Remove comments
    hex_data = re.sub(r'/\*.*?\*/', '', hex_data, flags=re.DOTALL)
    hex_data = re.sub(r'//.*?(,|$)', ',', hex_data)
    
    values = []
    for item in hex_data.split(','):
        item = item.strip()
        if item.startswith('0x'):
            values.append(int(item, 16))
            
    return values

def planar_to_image(tiles_data, num_tiles):
    # 8x8 tile = 32 bytes
    img_width = 128 # Arbitrary preview width
    img_height = ((num_tiles * 8) // img_width + 1) * 8
    
    bitmap = np.zeros((img_height, img_width), dtype=np.uint8)
    
    tile_x = 0
    tile_y = 0
    
    for t in range(num_tiles):
        offset = t * 32
        if offset + 32 > len(tiles_data):
            break
            
        tile_bytes = tiles_data[offset:offset+32]
        
        # 4 bytes per row => 4 bitplanes
        # SMS: 32 bytes.
        # usually 4 bytes for row 0 (Plane 0, 1, 2, 3)
        
        for row in range(8):
            # Bytes for this row
            p0 = tile_bytes[row * 4 + 0]
            p1 = tile_bytes[row * 4 + 1]
            p2 = tile_bytes[row * 4 + 2]
            p3 = tile_bytes[row * 4 + 3]
            
            for bit in range(8):
                # MSB first (Pixel 0 is Bit 7)
                mask = 1 << (7 - bit)
                val = 0
                if p0 & mask: val |= 1
                if p1 & mask: val |= 2
                if p2 & mask: val |= 4
                if p3 & mask: val |= 8
                
                bitmap[tile_y + row, tile_x + bit] = val * 16 # Scale for visibility
        
        tile_x += 8
        if tile_x >= img_width:
            tile_x = 0
            tile_y += 8
            
    return Image.fromarray(bitmap, mode='L')

data = parse_c_array(r'd:\@MIS PROYECTOS\OPA_SMS\src\main.c')
print(f"Parsed {len(data)} bytes")
img = planar_to_image(data, len(data)//32)
img.save('debug_tiles_preview.png')
print("Saved debug_tiles_preview.png")
