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

// zona de juego y caja del heroe dentro de su sprite de 24x24 (margen lateral como el original)
#define PLAY_TOP     48          // orig y=40 (+8): inicio de la zona de juego bajo la HUD
#define PLAY_BOTTOM  208         // orig y=200 (+8)
#define HB_L      4
#define HB_R      19      // ultimo pixel ocupado
#define HB_H      24
extern u32 taken;                    // bit = ID del objeto ya cogido / usado / abierto
extern u8 shakeT;                    // temblor corto al destruir un enemigo grande
extern bool gameOver;                // la partida ha terminado: el bucle principal vuelve al titulo
bool solidAt(s16 px, s16 py);
bool solidCol(s16 px, s16 y0, s16 y1);
void openDoor(const StaticDef* d);
void bossFlashPal(bool on);

// enemies.c
#define MAX_ENEMIES   6
#define EN_BABOSA     0
#define EN_RANA       1        // rana corredora: como la babosa pero invulnerable y con giros al azar
#define EN_ALMEJA     2        // almeja facil: se abre, dispara y solo es vulnerable abierta
#define EN_ALMEJA_D   3        // almeja dificil: patrulla y es invulnerable
#define EN_DISPARADOR 4        // dispara en horizontal cada 'cad' pasos; 4 impactos
#define EN_RANAS      5        // rana saltadora: salta en vertical, invulnerable
#define EN_PLANTA     6        // planta: se abre y lanza 2 bolas en parabola; 3 impactos
#define EN_TORRETA    7        // torreta: gira, dispara dirigido; solo vulnerable en reposo
#define EN_PULPO      8        // pulpo: cabeza 16x16 (4 impactos) + pies 16x16; patrulla; la variante 'dispara' se para y dispara cada 100..150 pasos
#define EN_BOMBONA    9        // motor de la puerta de la pantalla 7: 1 impacto, inofensiva; al explotar abre la puerta ID 8
extern const u8 EXSEQ[7];            // fotogramas de la explosion
bool feetAt(s16 px, s16 py);         // pies de un pulpo muerto: se puede subir encima
void spawnEnemy(u8 i);
void enemiesClear(void);
u8 enemiesShot(s16 px, s16 py);      // bala del heroe: 0 nada, 1 tocado, 2 muerto
bool enemiesUpdate(s16 x, s16 y, bool crouch, bool flip, bool dead, u8 invuln, u8 tick, s8* shotDir);
void enemiesKill(u8 type);           // pruebas

// boss.c
extern bool bossOn, bossDying;
void bossStart(void);
void endScreen(void);                // pantalla 50 y textos finales (tambien desde la depuracion)
bool bossShot(s16 px, s16 py);
void bossUpdate(Sprite* heroSpr, u8 hp);
void bossReset(void);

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
