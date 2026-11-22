#!/usr/bin/env python3
"""
Extractor de Sprites de Operation Alexandra (Amstrad CPC Plus → Sega Master System)
Autor: Generado para proyecto de port CPC→SMS
Descripción: Extrae el primer frame de animación del protagonista desde el archivo .cpr
             y lo convierte a formato PNG compatible con la paleta de Sega Master System
"""

import struct
import sys
from pathlib import Path
from PIL import Image

# Paleta del Amstrad CPC Plus (valores RGB de 12-bit convertidos a 8-bit)
# Estos son los 16 colores estándar del CPC, ajustar según el juego
CPC_PALETTE = [
    (0x00, 0x00, 0x00),  # 0: Negro
    (0x00, 0x00, 0x80),  # 1: Azul
    (0x00, 0x00, 0xFF),  # 2: Azul brillante
    (0x80, 0x00, 0x00),  # 3: Rojo
    (0x80, 0x00, 0x80),  # 4: Magenta
    (0x80, 0x00, 0xFF),  # 5: Malva
    (0xFF, 0x00, 0x00),  # 6: Rojo brillante
    (0xFF, 0x00, 0x80),  # 7: Rosa
    (0xFF, 0x00, 0xFF),  # 8: Magenta brillante
    (0x00, 0x80, 0x00),  # 9: Verde
    (0x00, 0x80, 0x80),  # 10: Cian
    (0x00, 0x80, 0xFF),  # 11: Azul cielo
    (0x80, 0x80, 0x00),  # 12: Amarillo
    (0x80, 0x80, 0x80),  # 13: Blanco
    (0x80, 0x80, 0xFF),  # 14: Azul pastel
    (0xFF, 0xFF, 0xFF),  # 15: Blanco brillante
]

# Conversión de paleta CPC a SMS (6-bit RGB: 2 bits por canal)
# SMS usa formato: --BBGGRR
def cpc_to_sms_color(r, g, b):
    """Convierte un color RGB de 8-bit a formato SMS de 6-bit"""
    sms_r = (r >> 6) & 0x03  # 2 bits para rojo
    sms_g = (g >> 6) & 0x03  # 2 bits para verde
    sms_b = (b >> 6) & 0x03  # 2 bits para azul
    return (sms_b << 4) | (sms_g << 2) | sms_r

SMS_PALETTE = [cpc_to_sms_color(r, g, b) for r, g, b in CPC_PALETTE]


class CPRAnalyzer:
    """Analizador de archivos .cpr de Amstrad CPC Plus"""
    
    def __init__(self, filepath):
        self.filepath = Path(filepath)
        self.data = None
        self.header = {}
        self.banks = []
        
    def load(self):
        """Carga el archivo .cpr en memoria"""
        with open(self.filepath, 'rb') as f:
            self.data = f.read()
        print(f"[+] Archivo cargado: {len(self.data)} bytes")
        
    def parse_header(self):
        """Parsea la cabecera del cartucho CPC Plus"""
        # Formato típico de cabecera .cpr:
        # Los primeros bytes suelen contener información del cartucho
        # Estructura puede variar, esto es una aproximación
        
        if len(self.data) < 128:
            print("[!] Archivo demasiado pequeño para ser un .cpr válido")
            return False
            
        # Buscar firma "RIFF" o estructura similar
        signature = self.data[0:4]
        print(f"[+] Firma del archivo: {signature.hex()}")
        
        # Los cartuchos CPC Plus suelen organizarse en bancos de 16KB
        total_banks = len(self.data) // 16384
        print(f"[+] Bancos detectados (16KB cada uno): {total_banks}")
        
        self.header['signature'] = signature
        self.header['total_banks'] = total_banks
        self.header['file_size'] = len(self.data)
        
        return True
        
    def find_sprite_data(self):
        """
        Busca patrones de datos que parezcan sprites en Mode 0
        Mode 0 del CPC: 160x200, 16 colores, 2 píxeles por byte
        Los sprites hardware suelen estar en zonas específicas de memoria
        """
        print("\n[+] Buscando datos de sprites...")
        
        # Patrón típico: bloques de 128 bytes (16x16 píxeles en Mode 0)
        # Cada sprite de 16x16 ocupa 128 bytes (16 líneas × 8 bytes/línea)
        
        sprite_candidates = []
        
        # Buscar en múltiples rangos (diferentes bancos del cartucho)
        search_ranges = [
            (0x4000, 0x8000, "Banco 1 (gráficos típicos)"),
            (0x8000, 0xC000, "Banco 2 (código/gráficos)"),
            (0xC000, 0x10000, "Banco 3 (datos)"),
            (0x10000, min(0x20000, len(self.data)), "Bancos superiores"),
        ]
        
        for search_start, search_end, description in search_ranges:
            if search_start >= len(self.data):
                continue
                
            search_end = min(search_end, len(self.data))
            print(f"[*] Buscando en {description} (0x{search_start:04X}-0x{search_end:04X})...")
            
            found_in_range = 0
            for offset in range(search_start, search_end - 128, 16):
                block = self.data[offset:offset+128]
                
                # Heurísticas mejoradas para detectar gráficos vs código
                unique_bytes = len(set(block))
                zero_count = block.count(0x00)
                ff_count = block.count(0xFF)
                
                # Detectar patrones de código ejecutable (instrucciones Z80 comunes)
                code_patterns = [b'\xC3', b'\xCD', b'\xED\x49', b'\x21', b'\x18']
                code_score = sum(1 for pattern in code_patterns if pattern in block)
                
                # Criterios para gráficos:
                # - Variedad moderada de bytes (no todo igual)
                # - No demasiados ceros o FFs consecutivos
                # - Bajo score de patrones de código
                if (8 < unique_bytes < 80 and 
                    zero_count < 100 and 
                    ff_count < 100 and 
                    code_score < 3):
                    sprite_candidates.append((offset, unique_bytes, code_score))
                    found_in_range += 1
            
            print(f"    → Encontrados {found_in_range} candidatos")
        
        # Ordenar por probabilidad (menos código, más variedad)
        sprite_candidates.sort(key=lambda x: (x[2], -x[1]))
        
        print(f"\n[+] Total: {len(sprite_candidates)} candidatos a sprites")
        print(f"[+] Mejores candidatos (ordenados por probabilidad):")
        for i, (offset, unique, code_score) in enumerate(sprite_candidates[:10]):
            print(f"    {i+1}. Offset 0x{offset:05X} - Variedad: {unique} bytes - Score código: {code_score}")
        
        return [offset for offset, _, _ in sprite_candidates]
        
    def extract_sprite(self, offset, width=16, height=16):
        """
        Extrae un sprite desde el offset especificado
        Mode 0: 2 píxeles por byte, cada píxel usa 4 bits
        """
        bytes_per_line = width // 2  # 2 píxeles por byte
        sprite_data = []
        
        for y in range(height):
            line_offset = offset + (y * bytes_per_line)
            line_data = []
            
            for x in range(bytes_per_line):
                if line_offset + x >= len(self.data):
                    byte_val = 0
                else:
                    byte_val = self.data[line_offset + x]
                
                # Decodificar 2 píxeles del byte (Mode 0)
                pixel1 = (byte_val >> 4) & 0x0F
                pixel2 = byte_val & 0x0F
                
                line_data.extend([pixel1, pixel2])
            
            sprite_data.append(line_data)
        
        return sprite_data
        
    def sprite_to_image(self, sprite_data, palette=None):
        """Convierte datos de sprite a imagen PIL"""
        if palette is None:
            palette = CPC_PALETTE
            
        height = len(sprite_data)
        width = len(sprite_data[0]) if height > 0 else 0
        
        # Crear imagen RGB
        img = Image.new('RGB', (width, height))
        pixels = img.load()
        
        for y in range(height):
            for x in range(width):
                color_index = sprite_data[y][x]
                if color_index < len(palette):
                    pixels[x, y] = palette[color_index]
                else:
                    pixels[x, y] = (255, 0, 255)  # Magenta para errores
        
        return img
        
    def generate_c_data(self, sprite_data, var_name="player_sprite"):
        """Genera código C con los datos del sprite para DevKitSMS"""
        c_code = f"// Sprite extraído de Operation Alexandra\n"
        c_code += f"// Tamaño: {len(sprite_data[0])}x{len(sprite_data)} píxeles\n\n"
        
        # Datos del sprite
        c_code += f"const unsigned char {var_name}[] = {{\n"
        
        for y, line in enumerate(sprite_data):
            c_code += "    "
            for x in range(0, len(line), 2):
                if x + 1 < len(line):
                    # Combinar 2 píxeles en un byte (formato SMS)
                    byte_val = (line[x] << 4) | line[x+1]
                    c_code += f"0x{byte_val:02X}, "
            c_code += f"  // Línea {y}\n"
        
        c_code += "};\n\n"
        
        # Paleta SMS
        c_code += f"const unsigned char {var_name}_palette[] = {{\n    "
        for i, color in enumerate(SMS_PALETTE):
            c_code += f"0x{color:02X}, "
            if (i + 1) % 8 == 0 and i < len(SMS_PALETTE) - 1:
                c_code += "\n    "
        c_code += "\n};\n"
        
        return c_code


def main():
    if len(sys.argv) < 2:
        print("Uso: python sprite_extractor.py <archivo.cpr> [--output <directorio>]")
        print("\nEjemplo:")
        print("  python sprite_extractor.py 'Operation Alexandra_v1.1.cpr' --output ../assets/")
        sys.exit(1)
    
    cpr_file = sys.argv[1]
    output_dir = Path("../assets")
    
    # Parsear argumentos
    if "--output" in sys.argv:
        idx = sys.argv.index("--output")
        if idx + 1 < len(sys.argv):
            output_dir = Path(sys.argv[idx + 1])
    
    output_dir.mkdir(parents=True, exist_ok=True)
    
    print("=" * 60)
    print("  Extractor de Sprites: Operation Alexandra (CPC → SMS)")
    print("=" * 60)
    
    # Cargar y analizar archivo
    analyzer = CPRAnalyzer(cpr_file)
    analyzer.load()
    
    if not analyzer.parse_header():
        print("[!] Error al parsear la cabecera")
        sys.exit(1)
    
    # Buscar sprites
    candidates = analyzer.find_sprite_data()
    
    if not candidates:
        print("[!] No se encontraron candidatos a sprites")
        print("[*] Intentando extracción desde offset predeterminado...")
        candidates = [0x4000]  # Offset por defecto
    
    # Extraer el primer candidato (probablemente el protagonista)
    print(f"\n[+] Extrayendo sprite desde offset 0x{candidates[0]:04X}...")
    sprite_data = analyzer.extract_sprite(candidates[0])
    
    # Generar imagen PNG
    img = analyzer.sprite_to_image(sprite_data)
    png_path = output_dir / "player_frame1.png"
    img.save(png_path)
    print(f"[✓] PNG guardado: {png_path}")
    
    # Generar código C
    c_code = analyzer.generate_c_data(sprite_data)
    c_path = output_dir / "player_sprite.h"
    with open(c_path, 'w') as f:
        f.write(c_code)
    print(f"[✓] Código C guardado: {c_path}")
    
    # Extraer más candidatos como referencia
    print(f"\n[+] Extrayendo sprites adicionales de referencia...")
    for i, offset in enumerate(candidates[1:6], start=2):  # Hasta 5 sprites más
        sprite_data = analyzer.extract_sprite(offset)
        img = analyzer.sprite_to_image(sprite_data)
        img.save(output_dir / f"sprite_candidate_{i}.png")
    
    print(f"\n[✓] Extracción completada. Revisa los archivos en: {output_dir}")
    print("\n[*] Próximos pasos:")
    print("    1. Verifica player_frame1.png para confirmar que es el protagonista")
    print("    2. Revisa player_sprite.h para usar en tu código SMS")
    print("    3. Si el sprite no es correcto, prueba con otros candidatos")


if __name__ == "__main__":
    main()
