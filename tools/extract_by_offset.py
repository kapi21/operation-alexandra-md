#!/usr/bin/env python3
"""
Extractor de Sprite por Offset Específico
Permite extraer un sprite desde un offset concreto una vez identificado visualmente
"""

import sys
from pathlib import Path
from sprite_extractor import CPRAnalyzer

def main():
    if len(sys.argv) < 3:
        print("Uso: python extract_by_offset.py <archivo.cpr> <offset_hex> [--output dir] [--name nombre]")
        print("\nEjemplo:")
        print("  python extract_by_offset.py 'Operation Alexandra_v1.1.cpr' 0x04E10 --name player")
        print("  python extract_by_offset.py 'Operation Alexandra_v1.1.cpr' 0x1A760 --name enemy1")
        sys.exit(1)
    
    cpr_file = sys.argv[1]
    offset_str = sys.argv[2]
    output_dir = Path("../assets")
    sprite_name = "sprite"
    
    # Parsear offset (soporta 0x1234 o 1234)
    if offset_str.startswith("0x") or offset_str.startswith("0X"):
        offset = int(offset_str, 16)
    else:
        offset = int(offset_str)
    
    # Parsear argumentos opcionales
    if "--output" in sys.argv:
        idx = sys.argv.index("--output")
        if idx + 1 < len(sys.argv):
            output_dir = Path(sys.argv[idx + 1])
    
    if "--name" in sys.argv:
        idx = sys.argv.index("--name")
        if idx + 1 < len(sys.argv):
            sprite_name = sys.argv[idx + 1]
    
    output_dir.mkdir(parents=True, exist_ok=True)
    
    print("=" * 60)
    print("  Extractor de Sprite por Offset")
    print("=" * 60)
    print(f"[+] Archivo: {cpr_file}")
    print(f"[+] Offset: 0x{offset:05X} ({offset} decimal)")
    print(f"[+] Nombre: {sprite_name}")
    
    # Cargar archivo
    analyzer = CPRAnalyzer(cpr_file)
    analyzer.load()
    
    if offset >= len(analyzer.data) - 128:
        print(f"[!] Error: Offset fuera de rango (archivo tiene {len(analyzer.data)} bytes)")
        sys.exit(1)
    
    # Extraer sprite
    print(f"\n[+] Extrayendo sprite desde offset 0x{offset:05X}...")
    sprite_data = analyzer.extract_sprite(offset)
    
    # Generar imagen
    img = analyzer.sprite_to_image(sprite_data)
    png_path = output_dir / f"{sprite_name}.png"
    img.save(png_path)
    print(f"[✓] PNG guardado: {png_path}")
    
    # Generar código C
    c_code = analyzer.generate_c_data(sprite_data, var_name=sprite_name)
    c_path = output_dir / f"{sprite_name}.h"
    with open(c_path, 'w') as f:
        f.write(c_code)
    print(f"[✓] Código C guardado: {c_path}")
    
    print(f"\n[✓] Extracción completada!")
    print(f"\n[*] Para usar en tu código SMS:")
    print(f"    #include \"{sprite_name}.h\"")
    print(f"    SMS_loadTiles({sprite_name}, 0, sizeof({sprite_name}));")
    print(f"    SMS_loadSpritePalette({sprite_name}_palette);")

if __name__ == "__main__":
    main()
