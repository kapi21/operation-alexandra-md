#ifndef TITLE_DATA_H
#define TITLE_DATA_H
#include <genesis.h>
#define TITLE_NTILES 149
#define TITLE_NCHARS 38
extern const u16 title_pal[16];
extern const u32 title_tiles[][8];
extern const u16 title_font[4][TITLE_NCHARS];   // [color: 0 verde, 1 morado, 2 rojo1, 3 rojo2][indice en " A-Z0-9:"]
#endif
