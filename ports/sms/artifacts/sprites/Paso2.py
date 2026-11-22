# --- LISTA DE MONTAJE MANUAL ---
PAREJAS = [
    (0, 0),   # Frame 0: Andar pie izquierdo
    (1, 1),   # Frame 1: Quieto 1
    (2, 2),   # Frame 2: Andar pie derecho
    (3, 3),   # Frame 3: Quieto 2
    (4, 4),   # Frame 4: Diagonal 1
    (5, 5),   # Frame 5: Diagonal 2
    (6, 6),   # Frame 6: Top 1
    (7, 7),   # Frame 7: Top 2
    (8, 8),   # Frame 8: Salto 1
    (9, 9),   # Frame 9: Salto 2
    (10, 10), # Frame 10: Agachado 1  <-- ¡AQUÍ FALTABA LA COMA!
    (11, 11)  # Frame 11: Agachado 2
]

# --- GENERADOR DE CÓDIGO FINAL ---
print(f"const unsigned char alexandra_tiles[] = {{")
total_tiles = 0

for i, (idx_t, idx_b) in enumerate(PAREJAS):
    # Comprobación de seguridad para que no falle si te pasas de índice
    if idx_t >= len(frames_top_fixed) or idx_b >= len(frames_bot):
        print(f"// Error: Indices fuera de rango ({idx_t}, {idx_b}) en el Frame {i}")
        continue

    ft = frames_top_fixed[idx_t]
    fb = frames_bot[idx_b]

    # 1. Fusionar Verticalmente (12px + 12px = 24px)
    combined = np.vstack((ft, fb))

    # 2. Padding Horizontal (12px -> 16px)
    h, w = combined.shape
    padded = np.pad(combined, ((0,0), (0, 16-w)), 'constant')

    # 3. Padding Vertical hasta 32px
    # (Añadimos 8 líneas vacías abajo para completar los 4 tiles de alto)
    padded = np.pad(padded, ((0, 8), (0, 0)), 'constant')

    print(f"    // Frame {i} (Top {idx_t} + Bot {idx_b})")

    # 4. Exportar Tiles
    for y in range(0, 32, 8):
        for x in range(0, 16, 8):
            tile = padded[y:y+8, x:x+8]
            hex_str = ""
            for row in tile:
                p0, p1, p2, p3 = 0, 0, 0, 0
                for bit_idx, px in enumerate(row):
                    mask = 1 << (7 - bit_idx)
                    if px & 1: p0 |= mask
                    if px & 2: p1 |= mask
                    if px & 4: p2 |= mask
                    if px & 8: p3 |= mask
                hex_str += f"0x{p0:02X},0x{p1:02X},0x{p2:02X},0x{p3:02X},"
            print(f"    {hex_str}")
            total_tiles += 1

print("};")
print(f"#define ALEX_NUM_TILES {total_tiles}")