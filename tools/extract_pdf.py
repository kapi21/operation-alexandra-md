#!/usr/bin/env python3
"""
Extractor de texto de PDFs de Operation Alexandra
Extrae información técnica de los documentos Making-of e Instrucciones
"""

import sys
from pathlib import Path
from pypdf import PdfReader

def extract_pdf_text(pdf_path):
    """Extrae todo el texto de un PDF"""
    try:
        reader = PdfReader(pdf_path)
        text = ""
        
        print(f"\n{'='*60}")
        print(f"  Extrayendo: {Path(pdf_path).name}")
        print(f"{'='*60}")
        print(f"[+] Páginas: {len(reader.pages)}")
        
        for i, page in enumerate(reader.pages, 1):
            page_text = page.extract_text()
            text += f"\n\n--- Página {i} ---\n\n"
            text += page_text
        
        return text
    
    except Exception as e:
        print(f"[✗] Error al leer {pdf_path}: {e}")
        return None

def main():
    if len(sys.argv) < 2:
        print("Uso: python extract_pdf.py <archivo.pdf> [salida.txt]")
        sys.exit(1)
    
    pdf_path = sys.argv[1]
    output_path = sys.argv[2] if len(sys.argv) > 2 else None
    
    # Extraer texto
    text = extract_pdf_text(pdf_path)
    
    if text:
        # Guardar o imprimir
        if output_path:
            with open(output_path, 'w', encoding='utf-8') as f:
                f.write(text)
            print(f"[✓] Texto guardado en: {output_path}")
        else:
            print(text)
        
        # Estadísticas
        lines = text.split('\n')
        words = text.split()
        print(f"\n[+] Líneas: {len(lines)}")
        print(f"[+] Palabras: {len(words)}")
        print(f"[+] Caracteres: {len(text)}")

if __name__ == "__main__":
    main()
