#ifndef PLAY_H
#define PLAY_H
// Estado y funciones que comparten los modulos de la partida (main.c, mdfx.c, save.c, pausemap.c). Lo que usan tambien los menus esta en game.h.
#include <genesis.h>
#include "world_data.h"

// main.c
extern const ScreenDef* cur;         // pantalla actual
extern u8 curN;
extern u16 sprPal;                   // paleta de los sprites del juego (PAL1 en las pantallas con luz, PAL2 en el resto)
extern bool shOn;                    // modo sombra del VDP activo
extern bool mapOn;                   // mapa de la pausa a la vista: frameEnd no toca la paleta
extern bool timing;                  // cuenta el tiempo de la partida
void shadowSet(bool on);

#define HP_MAX 10                    // vida maxima del heroe (segmentos de la barra)
extern u8 carried;                   // objeto que lleva el heroe (0xFF = ninguno)

// hud.c
void hudPut(u16 tile, u16 x, u16 y);
void hudInit(void);
void hudLabel(void);
void hudNumber(u32 v, const u16* digits, u16 row);
void hudUpdate(u8 hp);
void hudPanel(bool fill);
void showText(u16 id);               // id = TEXTO(n)
void waitFrames(u8 n);
void pauseDraw(u8 sel, bool full);
void pauseClose(void);
extern bool dbgScreen, god;          // depuracion: numero de pantalla / invulnerable
void dbgDraw(void);
void godDraw(void);

// mdfx.c: MODO MD en las pantallas de nieve
void flakesStart(void);
void flakesStop(void);
void flakesUpdate(void);
bool skyStart(void);                 // montanas y nubes con parallax; FALSE si el cielo no da para ello
void skyStop(void);
void skyUpdate(void);                // nubes con el viento
void bgScroll(s16 v);                // desplazamiento horizontal del fondo (temblores)
extern s16 bgShakeX;

// save.c: SRAM
void hiLoad(void);
void bestLoad(void);
void optLoad(void);

// pausemap.c: mapa de la pausa
void mapVisit(u8 n);
void mapReset(void);
void mapShow(void);
#endif
