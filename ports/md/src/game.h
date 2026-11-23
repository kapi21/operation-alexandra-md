#ifndef GAME_H
#define GAME_H
#include <genesis.h>
#include "hud_data.h"
#include "lang_data.h"
// Lo que comparten main.c (la partida) con menus.c (titulo, opciones, creditos, estadisticas) e intro.c

#define GAME_VERSION "1.4"          // tambien en la cabecera (src/boot/rom_head.c) y en release/README.txt

// VRAM: HUD desde TILE_USER_INDEX, fondo de la pantalla detras, fuente del titulo 160 tiles mas alla (el mapa de la pausa la pisa)
#define HUD_TILE_BASE   TILE_USER_INDEX
#define BG_TILE_BASE    (TILE_USER_INDEX + HUD_NTILES)
#define TITLE_TILE_BASE (BG_TILE_BASE + 160)

// opciones (se guardan en la SRAM). diff: 0 facil, 1 normal (el original), 2 dificil; swap: B dispara y A salta;
// md: MODO MD (fundidos, penumbra con sombra del VDP, copos de nieve)
typedef struct { u8 lang, music, sfx, diff, swap, upjump, md, cd; } Options;       // cd: musica del CD (MSU-MD) en vez de la FM, si hay MSU-MD
extern Options opt;
extern bool devMode;                 // modo desarrollador (arriba arriba abajo abajo izq der izq der B A en el titulo)
#define TX(id) texts[opt.lang][id]
#define TEXTO(n) (T_TEXTO1 + ((n) - 1) * 3)          // TEXTO_n del original: 3 lineas

// puntuacion (unidades de 100) y estadisticas de la partida
extern u32 score, hiScore, hiSaved;
extern u32 playSteps, bestTime;      // pasos de 50 Hz; bestTime 0 = sin record
extern u16 kills;
extern u8 itemsGot;

// estado de video
extern bool faded;                   // MODO MD: pantalla fundida a negro
extern Sprite* gHeroSpr;
extern Sprite* gPortrait;

// main.c
void frameEnd(void);                 // fin de paso: vblank (50 pasos/s tambien en NTSC) + paletas
void fadeOut(void);
void fadeIn(void);
void loadScreen(u8 n);
const SpriteDefinition* sprDef(const SpriteDefinition* d);   // MODO MD: la version del sprite con el contorno suavizado
void clearActors(void);
bool mapSeen(u8 n);
void hiSave(void);
void optSave(void);
void bestSave(void);

// menus.c
#define C_GREEN  0                   // colores de la fuente del titulo
#define C_PURPLE 1
#define C_RED1   2
#define C_RED2   3
extern u16 titleBase;                // primer tile de la fuente del titulo en la VRAM
void titleText(const char* t, u8 col, u8 row, u8 color);   // texto con la fuente del titulo (PAL2, plano A)
void titleScreen(void);
void statsScreen(bool won);          // informe de la mision (al acabar o al morir)
void castShow(void);                 // presentacion de personajes del final
void creditsRoll(void);              // rodillo de creditos del final
#endif
