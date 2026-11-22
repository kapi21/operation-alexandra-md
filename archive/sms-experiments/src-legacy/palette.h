#ifndef PALETTE_H
#define PALETTE_H

#include "SMSlib.h"

// Values from "Portando Colores de Amstrad a Master System.xlsx"
// The screen shows:
// Black: 0x00
// Dk Gray: 0x15
// Lt Gray: 0x2A
// Deep Blue: 0x01
// Cyan: 0x3C
// Alert Red: 0x03
// Snow White: 0x3F

const unsigned char hero_palette[] = {
    0x00, // 0: Negro (Transparencia)
    0x15, // 1: Gris Oscuro (Paredes)
    0x2A, // 2: Gris Claro (Reflejos)
    0x01, // 3: Azul Profundo (Sombras hielo) - Assigned to index 3 (Guessed)
    0x3C, // 4: Azul Cyan (Pantallas)
    0x03, // 5: Rojo Alerta (Luces)
    0x3F, // 6: Blanco Nieve (Luz maxima)

    // Fillers for the rest of the 16 colors (Gradients/Alternatives)
    0x15, 0x2A, 0x01, 0x3C, 0x03, 0x3F, 0x00, 0x15, 0x2A};

void setup_palette(void) {
  SMS_loadSpritePalette(hero_palette);
  SMS_loadBGPalette(hero_palette);
}

#endif
