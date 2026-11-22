import os
import re
import numpy as np

# CONFIGURATION
STILES_PATH = "operation-alexandra/project/vs 1/pantallas/stiles.asm"
PANTALLA18_PATH = "operation-alexandra/project/vs 1/pantallas/pantalla18.asm"
TILESET0_PATH = "operation-alexandra/project/vs 1/tileset0.bin"
TILESET1_PATH = "operation-alexandra/project/vs 1/tileset1.bin"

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
