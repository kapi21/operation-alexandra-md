#ifndef WORLD_DATA_H
#define WORLD_DATA_H
#include <genesis.h>
#define NUM_SCREENS 51
typedef struct { s16 y, x, range; s8 dir; u8 type, cad; } EnemyDef;   // type: 0 babosa, 1 rana corredora, 2/3 almeja facil/dificil horiz., 4/5 vert.
typedef struct { u8 id, kind, col, row, w, h; u16 rest; u8 aux; } StaticDef;   // kind: 0 botiquin, 1 arma, 2 objeto que se lleva, 3 generador, 4 botonera, 5 puerta, 6 texto
typedef struct { const u32 (*tiles)[8]; u16 ntiles; const u16* map; const u16 (*pal)[16]; const u8* col;
                 s8 nav[4]; u8 nEn; const EnemyDef* en; u8 nSt; const StaticDef* st; const u16* rest; u8 beam; } ScreenDef;   // beam: el indice 15 de PAL0/PAL1 es la tinta 8 (rayo)
extern const ScreenDef screens[NUM_SCREENS];
extern const u16 snowPal[8][16];
extern const u16 beamCol[2];
extern const u8 snowSky[NUM_SCREENS][40][2];   // MODO MD: por columna, filas [arriba, abajo) del cielo nevado (0,0 = sin cielo)
#endif
