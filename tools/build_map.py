import os
import re
import numpy as np

# CONFIGURATION
STILES_PATH = "operation-alexandra/project/vs 1/pantallas/stiles.asm"
PANTALLA18_PATH = "operation-alexandra/project/vs 1/pantallas/pantalla18.asm"
TILESET0_PATH = "operation-alexandra/project/vs 1/tileset0.bin"
TILESET1_PATH = "operation-alexandra/project/vs 1/tileset1.bin"
OUTPUT_C = "src/map_data.c"
OUTPUT_H = "src/map_data.h"

def decode_cpc_tile(tile_data):
    # Un tile CPC en Mode 0 es de 4x8 pixels. Ocupa 16 bytes (2 bytes de ancho, 8 de alto).
    img = np.zeros((8, 8), dtype=int)
    for y in range(8):
        b0 = tile_data[y * 2 + 0]
        p0 = ((b0>>1)&1) + ((b0>>5)&1)*2 + ((b0>>3)&1)*4 + ((b0>>7)&1)*8
        p1 = ((b0>>0)&1) + ((b0>>4)&1)*2 + ((b0>>2)&1)*4 + ((b0>>6)&1)*8
        
        b1 = tile_data[y * 2 + 1]
        p2 = ((b1>>1)&1) + ((b1>>5)&1)*2 + ((b1>>3)&1)*4 + ((b1>>7)&1)*8
        p3 = ((b1>>0)&1) + ((b1>>4)&1)*2 + ((b1>>2)&1)*4 + ((b1>>6)&1)*8
        
        # Duplicar píxeles horizontalmente para mantener relación de aspecto 1:1 en SMS
        img[y, 0] = p0
        img[y, 1] = p0
        img[y, 2] = p1
        img[y, 3] = p1
        img[y, 4] = p2
        img[y, 5] = p2
        img[y, 6] = p3
        img[y, 7] = p3
    return img

def to_sms_tile(tile_img):
    # Convertir a SMS 4bpp planar (32 bytes)
    sms_data = bytearray()
    for y in range(8):
        plane0 = 0
        plane1 = 0
        plane2 = 0
        plane3 = 0
        for x in range(8):
            color = tile_img[y, x]
            shift = 7 - x
            plane0 |= ((color & 1) >> 0) << shift
            plane1 |= ((color & 2) >> 1) << shift
            plane2 |= ((color & 4) >> 2) << shift
            plane3 |= ((color & 8) >> 3) << shift
        sms_data.extend([plane0, plane1, plane2, plane3])
    return sms_data

def load_and_decode_tileset(path):
    if not os.path.exists(path):
        print(f"Error: {path} not found.")
        return []
    with open(path, 'rb') as f:
        data = f.read()
    num_tiles = len(data) // 16
    sms_tiles = []
    for t in range(num_tiles):
        tile_data = data[t * 16 : (t + 1) * 16]
        tile_img = decode_cpc_tile(tile_data)
        sms_tile = to_sms_tile(tile_img)
        sms_tiles.append(sms_tile)
    return sms_tiles

def parse_stiles(path):
    with open(path, 'r', encoding='utf-8') as f:
        content = f.read()

    stiles = {}
    cleaned_lines = []
    for line in content.split('\n'):
        line_no_comment = line.split(';')[0].strip()
        if line_no_comment:
            cleaned_lines.append(line_no_comment)
            
    cleaned_content = '\n'.join(cleaned_lines)
    
    matches = re.finditer(r'(?:dstile_|dSTILE_|dsTile_)(\w+)\s+DB\s+(%[01]+|0x[0-9A-Fa-f]+|\d+)\s+DB\s+([\d,\s\+or#]+)', cleaned_content, re.IGNORECASE)
    
    for match in matches:
        label = match.group(1).lower()
        header_str = match.group(2).strip()
        tiles_str = match.group(3).strip()
        
        if header_str.startswith('%'):
            header = int(header_str[1:], 2)
        elif header_str.lower().startswith('0x'):
            header = int(header_str[2:], 16)
        else:
            header = int(header_str)
            
        tileset = (header >> 7) & 1
        width = ((header >> 4) & 7) + 1
        height = header & 0x0F
        
        tiles_str_clean = tiles_str.replace('\n', '').replace(' ', '')
        tiles = []
        for t in tiles_str_clean.split(','):
            if not t: continue
            tiles.append(int(t))
            
        stiles[label] = {
            "tileset": tileset,
            "width": width,
            "height": height,
            "tiles": tiles
        }
        
    return stiles

def parse_level(path, stiles):
    with open(path, 'r', encoding='utf-8') as f:
        lines = f.readlines()
        
    map_grid = [[0 for _ in range(40)] for _ in range(24)]
    section = 1
    
    line_idx = 0
    while line_idx < len(lines):
        line = lines[line_idx].split(';')[0].strip()
        line_idx += 1
        if not line:
            continue
            
        if line.startswith('DB'):
            bytes_str = line[2:].strip()
            if bytes_str == '255':
                section += 1
                continue
                
            parts = [p.strip() for p in bytes_str.split(',')]
            
            if section == 1:
                stile_name = parts[0].replace('stile_', '').replace('dSTILE_', '').replace('dstile_', '').lower()
                rep = int(parts[1])
                x = int(parts[2])
                y = int(parts[3])
                
                cols = (rep >> 4)
                rows = (rep & 0x0F)
                
                stile_label = stile_name
                stile = None
                for k, v in stiles.items():
                    if k == stile_label or (stile_label.isdigit() and k == f"{int(stile_label)}"):
                        stile = v
                        break
                        
                if stile is None:
                    print(f"Warning: stile '{stile_name}' not found for repetitivo.")
                    continue
                    
                sw = stile["width"]
                sh = stile["height"]
                ts = stile["tileset"]
                
                for r in range(rows):
                    for c in range(cols):
                        px = x + c * sw
                        py = y + r * sh
                        
                        for ty in range(sh):
                            for tx in range(sw):
                                gx = px + tx
                                gy = py + ty
                                map_y = gy - 5 + 4
                                
                                if 0 <= gx < 40 and 0 <= map_y < 24:
                                    tile_val = stile["tiles"][ty * sw + tx]
                                    # Codificar el tileset en el byte alto del identificador lógico
                                    val = (ts << 8) | tile_val
                                    map_grid[map_y][gx] = val
                                    
            elif section == 2:
                stile_name = parts[0].replace('stile_', '').replace('dSTILE_', '').replace('dstile_', '').lower()
                
                stile = None
                for k, v in stiles.items():
                    if k == stile_name or (stile_name.isdigit() and k == f"{int(stile_name)}"):
                        stile = v
                        break
                        
                if stile is None:
                    print(f"Warning: stile '{stile_name}' not found for individual.")
                    continue
                    
                sw = stile["width"]
                sh = stile["height"]
                ts = stile["tileset"]
                
                while line_idx < len(lines):
                    coord_line = lines[line_idx].split(';')[0].strip()
                    line_idx += 1
                    if not coord_line:
                        continue
                        
                    if coord_line.startswith('DB'):
                        c_parts = [p.strip() for p in coord_line[2:].split(',')]
                        cx = int(c_parts[0])
                        cy_str = c_parts[1]
                        
                        is_last = False
                        if 'or' in cy_str:
                            cy_val = int(cy_str.split('or')[0].strip())
                            is_last = True
                        elif '#' in cy_str:
                            cy_val = int(cy_str.replace('#', '0x'), 16) & 0x7F
                            is_last = True
                        else:
                            cy_val = int(cy_str)
                            if cy_val >= 128:
                                cy_val &= 0x7F
                                is_last = True
                                
                        for ty in range(sh):
                            for tx in range(sw):
                                gx = cx + tx
                                gy = cy_val + ty
                                map_y = gy - 5 + 4
                                if 0 <= gx < 40 and 0 <= map_y < 24:
                                    tile_val = stile["tiles"][ty * sw + tx]
                                    val = (ts << 8) | tile_val
                                    map_grid[map_y][gx] = val
                                    
                        if is_last:
                            break
                            
            elif section == 3:
                tx = int(parts[0])
                ty = int(parts[1])
                tile_val = int(parts[2])
                
                map_y = ty - 5 + 4
                if 0 <= tx < 40 and 0 <= map_y < 24:
                    # H Pantallas-Tiles.asm fin_stiles_pp: siempre JUEGO_TILES_1 (#4000 = tileset0)
                    ts = 0
                    val = (ts << 8) | tile_val
                    map_grid[map_y][tx] = val

    return map_grid

def main():
    print("Loading and decoding tilesets...")
    t0_tiles = load_and_decode_tileset(TILESET0_PATH)
    t1_tiles = load_and_decode_tileset(TILESET1_PATH)
    print(f"Loaded {len(t0_tiles)} tiles from Tileset 0, {len(t1_tiles)} tiles from Tileset 1.")

    print("Parsing stiles...")
    stiles = parse_stiles(STILES_PATH)
    print(f"Parsed {len(stiles)} super-tiles.")
    
    print("Parsing pantalla18...")
    raw_map_grid = parse_level(PANTALLA18_PATH, stiles)
    
    # Consolidación y remapeo de tiles
    unique_vals = set()
    for row in raw_map_grid:
        for val in row:
            if val != 0:
                unique_vals.add(val)
                
    sorted_unique_vals = sorted(list(unique_vals))
    
    # Mapeo: el 0 (vacío) se mantiene en 0
    tile_remap = {0: 0}
    next_sms_tile_id = 256
    
    consolidated_tiles_bytes = bytearray()
    
    for val in sorted_unique_vals:
        tile_remap[val] = next_sms_tile_id
        next_sms_tile_id += 1
        
        ts = (val >> 8) & 1
        tile_idx = val & 0xFF
        
        if ts == 0:
            tile_bytes = t0_tiles[tile_idx] if tile_idx < len(t0_tiles) else b'\x00'*32
        else:
            tile_bytes = t1_tiles[tile_idx] if tile_idx < len(t1_tiles) else b'\x00'*32
            
        consolidated_tiles_bytes.extend(tile_bytes)
        
    print(f"Consolidated {len(sorted_unique_vals)} unique background tiles (VRAM range 256 to {next_sms_tile_id - 1}).")
    
    # Re-mapear el grid del mapa
    final_map_grid = [[0 for _ in range(40)] for _ in range(24)]
    for y in range(24):
        for x in range(40):
            final_map_grid[y][x] = tile_remap[raw_map_grid[y][x]]
            
    # Escribir map_data.c y map_data.h
    c_content = '// Generated by tools/build_map.py\n#include "map_data.h"\n\n'
    c_content += "const unsigned int map_pantalla18[24 * 40] = {\n"
    for row in final_map_grid:
        c_content += "    " + ", ".join(f"0x{val:04X}" for val in row) + ",\n"
    c_content += "};\n"
    
    h_content = '#ifndef MAP_DATA_H\n#define MAP_DATA_H\n\n'
    h_content += "extern const unsigned int map_pantalla18[24 * 40];\n\n"
    h_content += "#endif\n"
    
    with open(OUTPUT_C, 'w') as f:
        f.write(c_content)
    with open(OUTPUT_H, 'w') as f:
        f.write(h_content)
    print(f"Generated {OUTPUT_C} and {OUTPUT_H}")
    
    # Escribir src/assets_maps.c y src/assets_maps.h
    maps_c_content = '// Generated by tools/build_map.py\n#include "assets_maps.h"\n\n'
    maps_c_content += "const unsigned char assets_maps_tiles[] = {\n"
    hex_vals = ', '.join(f"0x{b:02X}" for b in consolidated_tiles_bytes)
    maps_c_content += f"    {hex_vals}\n"
    maps_c_content += "};\n"
    maps_c_content += "const unsigned int assets_maps_tiles_size = sizeof(assets_maps_tiles);\n"
    
    maps_h_content = '#ifndef ASSETS_MAPS_H\n#define ASSETS_MAPS_H\n\n'
    maps_h_content += "extern const unsigned char assets_maps_tiles[];\n"
    maps_h_content += "extern const unsigned int assets_maps_tiles_size;\n\n"
    maps_h_content += "#endif\n"
    
    with open("src/assets_maps.c", 'w') as f:
        f.write(maps_c_content)
    with open("src/assets_maps.h", 'w') as f:
        f.write(maps_h_content)
    print("Generated src/assets_maps.c and src/assets_maps.h")

if __name__ == "__main__":
    main()
