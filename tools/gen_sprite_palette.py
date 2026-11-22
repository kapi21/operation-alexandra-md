"""
gen_sprite_palette.py
Genera las paletas SMS correctas desde las tintas hardware del CPC.

Fuentes del juego:
  TINTAS_JUEGO  (H Bloques1KB.asm) → paleta de sprites del juego (héroe + enemigos)
  PALETA0-7     (H Data.asm)       → paletas de fondo por pantalla
"""

# ------------------------------------------------------------
# Tabla completa de colores hardware CPC Plus (27 colores)
# Clave: byte hardware que se escribe al GateArray (0x40-0x5F)
# Valor: (R, G, B) en escala 0/128/255
# ------------------------------------------------------------
CPC_HW = {
    0x40: (128, 128, 128),  # Blanco (gris medio)
    0x41: (0,   0,   0  ),  # Negro  (valor alternativo)
    0x42: (0,   255, 128),  # Verde mar
    0x43: (255, 128, 255),  # Magenta pastel
    0x44: (0,   0,   128),  # Azul
    0x45: (255, 0,   128),  # Púrpura
    0x46: (0,   128, 128),  # Cian
    0x47: (255, 128, 128),  # Rosa / Carne
    0x48: (0,   0,   0  ),  # Negro (variante oscura)
    0x49: (255, 255, 128),  # Amarillo pastel
    0x4A: (255, 255, 0  ),  # Amarillo brillante
    0x4B: (255, 255, 255),  # Blanco brillante
    0x4C: (255, 0,   0  ),  # Rojo brillante
    0x4D: (255, 0,   255),  # Magenta brillante
    0x4E: (255, 128, 0  ),  # Naranja
    0x4F: (0,   255, 0  ),  # Verde brillante
    0x53: (0,   255, 255),  # Cian brillante
    0x54: (0,   0,   0  ),  # Negro
    0x55: (0,   0,   255),  # Azul brillante
    0x56: (0,   128, 0  ),  # Verde
    0x57: (0,   128, 255),  # Azul cielo
    0x58: (128, 0,   128),  # Magenta
    0x59: (128, 255, 128),  # Verde pastel
    0x5A: (128, 255, 0  ),  # Lima
    0x5B: (128, 255, 255),  # Cian pastel
    0x5C: (128, 0,   0  ),  # Rojo
    0x5D: (128, 0,   255),  # Malva
    0x5E: (128, 128, 0  ),  # Amarillo
    0x5F: (128, 128, 255),  # Azul pastel
}

def rgb_to_sms(r, g, b):
    """Convierte RGB (0/128/255) a byte SMS (formato --BBGGRR, 2 bits/canal)."""
    def q(v):
        if v < 64:  return 0
        if v < 192: return 2
        return 3
    return (q(b) << 4) | (q(g) << 2) | q(r)

def hw_to_sms(hw_byte):
    if hw_byte not in CPC_HW:
        print(f"  WARNING: valor HW desconocido 0x{hw_byte:02X}, usando negro")
        return 0x00
    r, g, b = CPC_HW[hw_byte]
    return rgb_to_sms(r, g, b)

def palette_to_c(name, inks_hw, comment=""):
    """Genera la declaración C de una paleta SMS de 16 entradas."""
    lines = []
    if comment:
        lines.append(f"// {comment}")
    lines.append(f"const unsigned char {name}[] = {{")
    for i, hw in enumerate(inks_hw):
        sms = hw_to_sms(hw)
        if hw in CPC_HW:
            r, g, b = CPC_HW[hw]
            color_name = f"RGB({r},{g},{b})"
        else:
            color_name = "desconocido"
        # El índice 0 de la paleta de sprites SMS es siempre transparente
        if i == 0:
            lines.append(f"    0x00, // {i:2d}: transparente (CPC ink 0 = 0x{hw:02X} {color_name})")
        else:
            lines.append(f"    0x{sms:02X}, // {i:2d}: 0x{hw:02X} = {color_name}")
    lines.append("};")
    return "\n".join(lines)

# ------------------------------------------------------------
# TINTAS_JUEGO (H Bloques1KB.asm) — paleta de sprites en juego
# DB #4f,#54,#44,#55,#5c,#5d,#56,#4c,#46,#5e,#40,#5f,#4e,#47,#4a,#4b
# ------------------------------------------------------------
TINTAS_JUEGO = [
    0x4F,  # ink 0  → Verde brillante  (→ transparente en SMS)
    0x54,  # ink 1  → Negro
    0x44,  # ink 2  → Azul
    0x55,  # ink 3  → Azul brillante
    0x5C,  # ink 4  → Rojo
    0x5D,  # ink 5  → Malva
    0x56,  # ink 6  → Verde
    0x4C,  # ink 7  → Rojo brillante
    0x46,  # ink 8  → Cian
    0x5E,  # ink 9  → Amarillo
    0x40,  # ink 10 → Blanco/Gris
    0x5F,  # ink 11 → Azul pastel
    0x4E,  # ink 12 → Naranja
    0x47,  # ink 13 → Rosa/Carne
    0x4A,  # ink 14 → Amarillo brillante
    0x4B,  # ink 15 → Blanco brillante
]

# ------------------------------------------------------------
# PALETA0 (H Data.asm) — paleta de fondo, pantalla 18
# DB #54,#5f,#54,#4b,#54,#54,#54,#5f,#54,#54,#54,#5d,#54,#54,#54,#54,#4b
# (primer byte es el border, se descarta; tomamos los 16 siguientes)
# ------------------------------------------------------------
PALETA0 = [
    0x54,  # ink 0  → Negro
    0x5F,  # ink 1  → Azul pastel
    0x54,  # ink 2  → Negro
    0x4B,  # ink 3  → Blanco brillante
    0x54,  # ink 4  → Negro
    0x54,  # ink 5  → Negro
    0x54,  # ink 6  → Negro
    0x5F,  # ink 7  → Azul pastel
    0x54,  # ink 8  → Negro
    0x54,  # ink 9  → Negro
    0x54,  # ink 10 → Negro
    0x5D,  # ink 11 → Malva
    0x54,  # ink 12 → Negro
    0x54,  # ink 13 → Negro
    0x54,  # ink 14 → Negro
    0x54,  # ink 15 → Negro
]

if __name__ == "__main__":
    print("=" * 60)
    print("Paleta SPRITES (TINTAS_JUEGO — H Bloques1KB.asm)")
    print("=" * 60)
    print(palette_to_c(
        "palette_hero",
        TINTAS_JUEGO,
        "TINTAS_JUEGO (H Bloques1KB.asm) -> paleta hardware CPC -> SMS"
    ))
    print()
    print("=" * 60)
    print("Paleta FONDO (PALETA0 - H Data.asm, pantalla 18)")
    print("=" * 60)
    print(palette_to_c(
        "palette_bg",
        PALETA0,
        "PALETA0 (H Data.asm) -> paleta hardware CPC -> SMS"
    ))
