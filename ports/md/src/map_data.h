#ifndef MAP_DATA_H
#define MAP_DATA_H
#include <genesis.h>
#include "world_data.h"
#define MAP_NTILES 386
#define MAP_FRAME_TILE 378     // 8 tiles del marco (sprite 4x2)
extern const u32 map_tiles[MAP_NTILES][8];
extern const u16 map_pal[2][16];
extern const u8 mapPos[NUM_SCREENS][2];      // columna y fila (0..9) de cada pantalla en el mapa; 255 = no esta
extern const u16 mapCell[NUM_SCREENS][8];    // 4x2 entradas de tilemap (paleta << 13 | tile del mapa)
#endif
