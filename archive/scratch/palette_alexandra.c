// Paleta adaptada para 'Operation Alexandra' (SMS Format 00BBGGRR)
const unsigned char palette_alexandra[] = {
    0x00, // 0: Negro (Transparente)
    0x30, // 1: Azul Brillante (Hielo/Fondo)
    0x08, // 2: Verde Oscuro (Detalles militares)
    0x0C, // 3: Verde Brillante (Pantallas)
    0x02, // 4: Rojo Oscuro (Sombras traje)
    0x03, // 5: Rojo Brillante (Luces traje/Enemigos)
    0x15, // 6: Gris Oscuro (Metal Base) - Esencial para la base
    0x2A, // 7: Gris Claro (Metal Brillo)
    0x3F, // 8: Blanco Puro (Destellos)
    0x0A, // 9: Cian Oscuro (Cristales)
    0x3C, // 10: Cian Brillante (Tecnología)
    0x0F, // 11: Amarillo (Items/Disparos)
    0x01, // 12: Azul muy oscuro (Sombras profundas)
    0x32, // 13: Morado (Detalles alienígenas?)
    0x1C, // 14: Naranja (Fuego)
    0x35  // 15: Lila (Misc)
};

// Instrucción para cargarla:
// SMS_loadSpritePalette(palette_alexandra);