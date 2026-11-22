#ifndef TITLE_DATA_H
#define TITLE_DATA_H
#include <genesis.h>
#define TITLE_NTILES 218
#define TITLE_NCHARS 56
extern const u16 title_pal[16];
extern const u32 title_tiles[][8];
extern const u16 title_font[4][TITLE_NCHARS];   // [color: 0 verde, 1 morado, 2 rojo1, 3 rojo2][indice del caracter: title_cmap]
extern const u8 title_cmap[128];                // codigo del texto -> indice en title_font (0xFF = no existe)
extern const u16 title_tri;                      // tile del triangulo de los menus
#endif
