#ifndef GAME_H
#define GAME_H
#include <genesis.h>
// funciones de main.c que usan otros modulos
void frameEnd(void);                                   // fin de paso: vblank (50 pasos/s tambien en NTSC) + paletas
void titleText(const char* t, u8 col, u8 row, u8 color);   // texto con la fuente del titulo (PAL2, plano A)
extern u16 titleBase;                                  // primer tile de la fuente del titulo en la VRAM
#endif
