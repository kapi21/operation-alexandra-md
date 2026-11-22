#!/usr/bin/env python3
"""
Visualizador de Múltiples Candidatos de Sprites
Extrae y muestra los mejores N candidatos para inspección visual
"""

import sys
from pathlib import Path
from sprite_extractor import CPRAnalyzer

def main():
    if len(sys.argv) < 2:
        print("Uso: python view_candidates.py <archivo.cpr> [--count N] [--output dir]")
        print("\nEjemplo:")
        print("  python view_candidates.py 'Operation Alexandra_v1.1.cpr' --count 20")
        sys.exit(1)
    
    cpr_file = sys.argv[1]
    output_dir = Path("../assets/candidates")
    count = 20
    
    # Parsear argumentos
    if "--output" in sys.argv:
        idx = sys.argv.index("--output")
        if idx + 1 < len(sys.argv):
            output_dir = Path(sys.argv[idx + 1])
    
    if "--count" in sys.argv:
        idx = sys.argv.index("--count")
        if idx + 1 < len(sys.argv):
            count = int(sys.argv[idx + 1])
    
    output_dir.mkdir(parents=True, exist_ok=True)
    
    print("=" * 70)
    print("  Visualizador de Candidatos de Sprites - Operation Alexandra")
    print("=" * 70)
    
    # Cargar y analizar
    analyzer = CPRAnalyzer(cpr_file)
    analyzer.load()
    analyzer.parse_header()
    
    # Buscar candidatos
    candidates = analyzer.find_sprite_data()
    
    if not candidates:
        print("[!] No se encontraron candidatos")
        sys.exit(1)
    
    # Extraer los mejores N candidatos
    print(f"\n[+] Extrayendo los mejores {min(count, len(candidates))} candidatos...")
    
    for i, offset in enumerate(candidates[:count]):
        sprite_data = analyzer.extract_sprite(offset)
        img = analyzer.sprite_to_image(sprite_data)
        
        # Guardar con nombre descriptivo
        filename = f"candidate_{i+1:02d}_offset_0x{offset:05X}.png"
        img.save(output_dir / filename)
        
        if (i + 1) % 5 == 0:
            print(f"[*] Procesados {i+1}/{min(count, len(candidates))}...")
    
    print(f"\n[✓] Extracción completada!")
    print(f"[✓] Archivos guardados en: {output_dir}")
    print(f"\n[*] Revisa las imágenes para identificar sprites del juego:")
    print(f"    - Busca patrones reconocibles (personajes, enemigos, objetos)")
    print(f"    - Los primeros candidatos tienen mayor probabilidad de ser gráficos")
    print(f"    - Anota el offset del sprite que quieras usar")

if __name__ == "__main__":
    main()
