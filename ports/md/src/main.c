#include <genesis.h>
#include "resources.h"
#include "hud_data.h"
#include "world_data.h"
#include "light_data.h"
#include "title_data.h"
#include "sound.h"
#include "intro.h"
#include "game.h"
#include "play.h"
#include "lang_data.h"
#include "map_data.h"
#include "sky_data.h"
#include "test.h"
#include "intro_data.h"

#define WALK_SPEED 2      // px por frame

// Trayectorias del original (H Bloques1KB.asm): px por paso, un paso cada 2 frames
static const u8 JUMP_UP[]   = { 8, 8, 6, 6, 4, 4, 2, 2, 0, 0, 0 };   // 3 pasos de pausa arriba: PATH_SALTO_VERTICAL sigue con 3 ceros
static const u8 FALL_DOWN[] = { 2, 4, 4, 6, 6, 8 };   // luego 8 (GRAVEDAD)
#define JUMP_LEN  sizeof(JUMP_UP)
#define FALL_LEN  sizeof(FALL_DOWN)

u8 shakeT = 0;                      // temblor de pantalla de las explosiones grandes de enemigos (fotogramas restantes)
u16 sprPal = PAL2;          // paleta de los sprites del juego (PAL1 en las pantallas con efecto de luz, PAL2 en el resto)
Sprite* gHeroSpr = NULL;
const ScreenDef* cur;     // pantalla actual
u8 curN;
u32 taken = 0;                   // bit = ID del objeto (TABLA_OBJETOS del original, pero 1 = ya cogido/usado/abierto)
static u32 suppressed = 0;       // IDs desactivados hasta recargar la pantalla (texto sin desactivar del original)

// ---------------- opciones (menu del titulo; se guardan en la SRAM) ----------------
Options opt = { LANG_EN, 7, 7, 1, 0, 1, 0, 1 };
#ifdef TEST_GAME
bool devMode = TRUE;       // los builds de prueba usan las teclas de depuracion
#else
bool devMode = FALSE;      // modo desarrollador: arriba arriba abajo abajo izq der izq der B A en el titulo
#endif
static const u8 INVULN_BY_DIFF[3] = { 120, 60, 40 };   // pasos de invulnerabilidad tras una herida (normal = INTERVALO_INVULNERABLE)

bool solidAt(s16 px, s16 py)
{
    if (px < 0 || py < 0 || px >= 320 || py >= 224) return TRUE;
    if (cur->col[(py >> 3) * 40 + (px >> 3)] != 0) return TRUE;           // 1 = duro, 2 = mortal (tambien duro)
    for (u8 i = 0; i < cur->nSt; i++)         // las puertas cerradas son solidas
    {
        const StaticDef* s = &cur->st[i];
        if (s->kind == 5 && !(taken & (1UL << s->id)) && (px >> 3) >= s->col && (px >> 3) < s->col + s->w
            && (py >> 3) >= s->row && (py >> 3) < s->row + s->h) return TRUE;
    }
    return FALSE;
}

// Durezas que matan (DUREZAS_MATAN, tiles 132..136 del original): bloquean como un muro y hieren al heroe al tocarlas
static bool deadAt(s16 px, s16 py)
{
    if (px < 0 || py < 0 || px >= 320 || py >= 224) return FALSE;
    return cur->col[(py >> 3) * 40 + (px >> 3)] == 2;
}
static bool deadCol(s16 px, s16 y0, s16 y1)
{
    for (s16 y = y0; y <= y1; y += 8) if (deadAt(px, y)) return TRUE;
    return deadAt(px, y1);
}
static bool deadRow(s16 py, s16 x0, s16 x1)
{
    for (s16 x = x0; x <= x1; x += 8) if (deadAt(x, py)) return TRUE;
    return deadAt(x1, py);
}


// Hay obstaculo en la columna px entre y0..y1 (incl.)
bool solidCol(s16 px, s16 y0, s16 y1)
{
    for (s16 y = y0; y <= y1; y += 8) if (solidAt(px, y) || feetAt(px, y)) return TRUE;
    return solidAt(px, y1) || feetAt(px, y1);
}
// Hay obstaculo en la fila py entre x0..x1 (incl.)
static bool solidRow(s16 py, s16 x0, s16 x1)
{
    for (s16 x = x0; x <= x1; x += 8) if (solidAt(x, py) || feetAt(x, py)) return TRUE;
    return solidAt(x1, py) || feetAt(x1, py);
}

// estadisticas de la partida (version MD): tiempo en pasos de 50 Hz (cuenta frameEnd mientras 'timing'; sin la pausa ni el final)
u32 playSteps = 0, bestTime = 0;     // bestTime: 0 = sin record (SRAM)
bool timing = FALSE;
u16 kills = 0;
u8 itemsGot = 0;

// ---------------- disparos y enemigos ----------------
#define MAX_BULLETS   5        // DISPARO0..4 del original
#define BULLET_SPEED  6        // px por frame (original: 3 bytes/paso)
#define BULLET_VSPEED 5        // px por frame en vertical (original: 10 px/paso)
#define SHOT_SHORT    18       // frames de vuelo del disparo corto horizontal (ajustado a ojo contra el original: un paso menos)
#define SHOT_SHORT_DIAG 14     // en oblicuo (original LONG_DISPARO_OB=7)
#define SHOT_SHORT_VERT 17     // vertical: la diagonal + 3 frames (~2 ladrillos de 8 px a 5 px/frame)
#define FIRE_INTERVAL 24       // INTERVALO_DISPARO=12 pasos del original x 2 frames por paso
typedef struct { u8 st; s16 x, y, vx, vy; u8 t; Sprite* spr; } Bullet;   // st: 0 libre, 1 vuela, 2 explota
static Bullet bullets[MAX_BULLETS];
// ---------------- estado del heroe que ve el HUD (hud.c) ----------------
#ifdef TEST_LONGSHOT
static bool longShot = TRUE;            // objeto 10 del original (TABLA_OBJETOS+10 == 0): disparo largo
#else
static bool longShot = FALSE;           // por defecto el disparo es corto; el objeto lo alarga
#endif
u8  carried = 0xFF;                // objeto que lleva el heroe (lata, valvula...); 0xFF = ninguno
u32 score = 0, hiScore = 0;     // en unidades de 100 puntos (el original imprime 4 digitos + "00")

// nombres antiguos (se usan en muchos sitios): ahora disparan los efectos del original
static void sfxShot(void) { fxPlay(longShot ? FX_DISPARO_PROTA_L : FX_DISPARO_PROTA); }
static void sfxPick(void) { fxPlay(FX_COGER_OBJETO); }

// ---------------- pantallas ----------------
void clearActors(void)
{
    flakesStop();
    enemiesClear();
    for (u8 i = 0; i < MAX_BULLETS; i++)
        if (bullets[i].st) { SPR_releaseSprite(bullets[i].spr); bullets[i].st = 0; }
}

static void restoreStatic(const StaticDef* st)          // vuelve a pintar el fondo bajo el objeto
{
    if (st->kind == 3 || st->kind == 6 || st->kind == 9 || st->kind == 10) return;          // invisibles: no hay nada que repintar
    for (u8 r = 0; r < st->h; r++)
        for (u8 c = 0; c < st->w; c++)
        {
            u16 e = cur->rest[st->rest + r * st->w + c];
            VDP_setTileMapXY(BG_B, (e & 0xE000) | (BG_TILE_BASE + (e & 0x1FFF)), st->col + c, st->row + r);
        }
}

// ---------------- efectos de luz (original: EFECTO_PARPADEO / PENUMBRA / RECUPERA, cambio de tintas) ----------------
// Sin el generador (ID 5): pantallas 18-21 parpadean, 27-29 en penumbra. El HUD (PAL3) no se ve afectado.
// Parpadeo: luz normal 250..760 frames; luego 50 frames en los que cada frame es oscuro con prob. 176/256.
static u16 darkPal[3][16];
static const u16* normPal[3];
static u8 lightMode = 0;        // 0 sin efecto, 1 parpadeo, 2 penumbra, 3 recupera (parpadea hasta cambiar de pantalla)
static u8 lightPhase = 1;       // 1 espera, 2 parpadeando
static u16 lightT = 0;

// Pantallas con efecto de luz (18-21 parpadeo, 27-29 penumbra): el fondo usa SOLO la paleta 0 (export_md_world.py), la paleta 1 es la del heroe y los sprites del juego
// van en ella; asi se oscurecen todos a la vez en el vblank y el retrato del HUD (paleta 2) no parpadea.
#define IS_LIGHT_SCREEN(n) (((n) >= 18 && (n) <= 21) || ((n) >= 27 && (n) <= 29))
static volatile bool palPending = FALSE, palDark = FALSE, palFlash = FALSE;
static u16 flashPal[2][16];         // paleta clara del destello del jefe (se escribe en el vblank, como la luz)

// nieve (pantallas 1,4,5,26 / 2,3,6,17): el original cambia las tintas del cielo cada 2 fotogramas (PALETA0..7); aqui se
// recorre snowPal[8] en la paleta 1, que solo usan los tiles de nieve de esas pantallas
static bool snowOn = FALSE;
static u8 snowStep = 0, snowT = 0;
static bool beamOn = FALSE, beamYel = FALSE;
static u8 beamT = 0;

// El juego va a 50 pasos por segundo como el CPC en cualquier consola: en NTSC (60 Hz) se espera un vblank de mas cada 5 pasos,
// asi que la velocidad, los saltos y todos los temporizadores son los del original tambien en una Mega Drive americana/japonesa.
static bool ntsc = FALSE;
static u8 ntscN = 0;

bool shOn = FALSE;
bool mapOn = FALSE;          // mapa de la pausa a la vista: frameEnd no toca la paleta (nieve, rayo, luz)
bool faded = FALSE;
static bool fadeBusy = FALSE;     // MODO MD: pantalla fundida a negro / fundido en marcha (los efectos de paleta esperan)
void shadowSet(bool on) { if (on != shOn) { VDP_setHilightShadow(on); shOn = on; } }
// escribe colores en la CRAM al empezar el vblank (con el haz dibujando, aunque sea el negro de la pantalla apagada, salen puntos en consola)
void palSafe(u16 first, const u16* cols, u16 n)
{
    VDP_waitVSync();
    PAL_setColors(first, cols, n, CPU);
}
void frameEnd(void)
{
    SYS_doVBlankProcess();
    if (timing) playSteps++;
    if (ntsc && ++ntscN >= 5) { ntscN = 0; SYS_doVBlankProcess(); }
    // Paletas: SIEMPRE en el vblank y por CPU justo despues del proceso de vblank (cambiarlas con el haz dibujando o encolarlas por DMA detras de los tiles de
    // sprites dejaba puntos de basura sobre el HUD en el parpadeo de la luz)
    if (faded || fadeBusy || mapOn) return;
    bool wrote = palPending;
    if (palPending)
    {
        if (palFlash) { PAL_setPalette(PAL0, flashPal[0], CPU); PAL_setPalette(PAL1, flashPal[1], CPU); }
        else if (opt.md && IS_LIGHT_SCREEN(curN))      // MODO MD: la penumbra es el modo sombra del VDP (el fondo a media luz; HUD y sprites con prioridad, no)
        {
            PAL_setPalette(PAL0, normPal[0], CPU); PAL_setPalette(PAL1, normPal[1], CPU);
            shadowSet(palDark);
        }
        else { PAL_setPalette(PAL0, palDark ? darkPal[0] : normPal[0], CPU); PAL_setPalette(PAL1, palDark ? darkPal[1] : normPal[1], CPU); }
        palPending = FALSE;
    }
    // rayo (pantallas 33+ con tinta 8): naranja / amarillo cada 2 fotogramas (myInt2..4 del original); se reescribe tras cualquier cambio de paleta
    if (beamOn)
    {
        bool chg = wrote;
        if (++beamT >= 2) { beamT = 0; beamYel = !beamYel; chg = TRUE; }
        if (chg) { PAL_setColor(15, beamCol[beamYel]); PAL_setColor(16 + 15, beamCol[beamYel]); }
    }
    if (snowOn && !opt.md && ++snowT >= 2)
    {
        snowT = 0; snowStep = (snowStep + 1) & 7;
        normPal[1] = snowPal[snowStep];
        PAL_setPalette(PAL1, snowPal[snowStep], CPU);
    }
}

// ---------------- MODO MD: fundidos a negro ----------------
// fadeOut: la paleta entera (64 colores) baja a negro en 8 pasos de 2 fotogramas y la pantalla se apaga; mientras 'faded', loadScreen no la
// vuelve a encender, asi la pantalla siguiente se prepara a oscuras. fadeIn: lee la paleta ya cargada y sube desde negro. Sin MODO MD no hacen nada.
static void fadeWrite(const u16* src, u8 k)          // k/8 de brillo
{
    u16 t[64];
    for (u8 i = 0; i < 64; i++)
    {
        u16 c = src[i];
        u16 r = ((c >> 1) & 7) * k / 8, g = ((c >> 5) & 7) * k / 8, b = ((c >> 9) & 7) * k / 8;
        t[i] = (b << 9) | (g << 5) | (r << 1);
    }
    PAL_setColors(0, t, 64, CPU);
}
void fadeOut(void)
{
    if (!opt.md || faded) return;
    frameEnd();                                    // que se apliquen los cambios de paleta pendientes
    fadeBusy = TRUE;
    u16 src[64]; PAL_getColors(0, src, 64);
    for (s8 k = 7; k >= 0; k--) { frameEnd(); VDP_waitVSync(); fadeWrite(src, k); }      // cada paso justo al empezar el vblank (CRAM sin puntos)
    VDP_setEnable(FALSE);
    frameEnd();
    // con la pantalla ya apagada se devuelve la paleta: si la pantalla siguiente no carga otra (p. ej. del titulo a las opciones,
    // que comparten fondo), fadeIn sube desde negro hasta esta y no se queda en negro
    palSafe(0, src, 64);
    faded = TRUE; fadeBusy = FALSE;
}
void fadeIn(void)
{
    if (!faded) return;
    u16 src[64]; PAL_getColors(0, src, 64);
    VDP_waitVSync(); fadeWrite(src, 0);
    VDP_setEnable(TRUE);
    faded = FALSE; fadeBusy = TRUE;
    for (u8 k = 1; k <= 8; k++) { frameEnd(); VDP_waitVSync(); fadeWrite(src, k); }
    fadeBusy = FALSE;
}

static void applyPal(bool dark)
{
    palDark = dark; palFlash = FALSE; palPending = TRUE;      // se aplica en frameEnd() (vblank)
}
static void lightNext(void) { lightT = 250 + (random() & 255) + (random() & 255); }

static void initLight(u8 n)
{
    normPal[0] = cur->pal[0]; normPal[1] = IS_LIGHT_SCREEN(n) ? hero.palette->data : cur->pal[1]; normPal[2] = hero.palette->data;
    for (u8 p = 0; p < 3; p++)
        for (u8 k = 0; k < 16; k++)
        {
            u16 w = normPal[p][k];
            darkPal[p][k] = dark_lut[(((w >> 9) & 7) << 6) | (((w >> 5) & 7) << 3) | ((w >> 1) & 7)];
        }
    lightMode = 0;
    if (!(taken & (1UL << 5))) { if (n >= 18 && n <= 21) lightMode = 1; else if (n >= 27 && n <= 29) lightMode = 2; }
    lightPhase = 1; lightNext();
    applyPal(lightMode == 2);
}

static void lightUpdate(void)
{
    if (lightMode != 1 && lightMode != 3) return;
    if (lightPhase == 1) { if (--lightT == 0) { lightPhase = 2; lightT = 50; } }
    else
    {
        applyPal((random() & 255) < 176);
        if (--lightT == 0) { applyPal(FALSE); lightPhase = 1; lightNext(); }
    }
}

static void lightRecover(void) { lightMode = 3; lightPhase = 2; lightT = 50; }   // al usar la gasolina en el generador

// mapa de la pausa: pantallas visitadas en esta partida (bit n)

void loadScreen(u8 n)
{
    clearActors();
    SPR_update();
    sprPal = IS_LIGHT_SCREEN(n) ? PAL1 : PAL2;
    if (gHeroSpr) SPR_setPalette(gHeroSpr, sprPal);
    VDP_setEnable(FALSE);
    bgShakeX = 0; skyStop();
    cur = &screens[n]; curN = n; suppressed = 0;
    mapVisit(n);
    // tiles por DMA desde la ROM (datos const: la DMA lee directamente de ahi) y el mapa fila a fila con autoincremento
    // (antes 1120 VDP_setTileMapXY sueltos: ~5,5 fotogramas por pantalla)
    VDP_loadTileData((const u32*) cur->tiles, BG_TILE_BASE, cur->ntiles, DMA);
    VDP_setTileMapDataRectEx(BG_B, cur->map, BG_TILE_BASE, 0, 0, 40, 28, 40, CPU);
    VDP_clearTileMapRect(BG_B, 40, 0, 24, 28);                // columnas del plano que no se ven: en los temblores asoman por el borde (se veia una linea de basura)
    if (n != 0 && n != 50) VDP_clearTileMapRect(BG_B, 0, 0, 40, 6);     // bajo el HUD: las 4 primeras filas del escenario las tapa el HUD en el original; aqui se verian por sus pixeles transparentes
    for (u8 i = 0; i < cur->nSt; i++)
        if (taken & (1UL << cur->st[i].id)) restoreStatic(&cur->st[i]);
    for (u8 i = 0; i < cur->nEn && i < MAX_ENEMIES; i++) spawnEnemy(i);
    initLight(n);
    bool shadowLight = opt.md && IS_LIGHT_SCREEN(n);          // MODO MD: penumbra con el modo sombra del VDP en vez de la paleta oscura
    shadowSet(shadowLight && palDark);
    snowOn = (n == 1 || n == 2 || n == 3 || n == 4 || n == 5 || n == 6 || n == 17 || n == 26); snowStep = 0; snowT = 0;
    beamOn = cur->beam; beamT = 0; beamYel = FALSE;      // la paleta exportada ya trae el naranja en el indice 15
    if (dbgScreen) dbgDraw();
    if (opt.md && snowOn)                                     // MODO MD: el cielo quieto (sin los copos de tinta del original) y nieve de sprites
    {
        static u16 calm[16];
        bool sky = skyStart();                                // montanas y nubes con parallax (si el cielo da para ello)
        for (u8 k = 0; k < 16; k++) calm[k] = (k >= 2 && k <= 13) ? (sky ? sky_pal[k] : 0) : normPal[1][k];
        normPal[1] = calm;
        flakesStart();
    }
    // paletas al final y todas juntas en el vblank: aunque la pantalla este apagada, cambiar la CRAM con el haz dibujando deja puntos
    // sueltos en consola (se veian en el negro de los fundidos y de los cambios de pantalla)
    u16 pal[48];
    memcpy(pal, (palDark && !shadowLight) ? darkPal[0] : normPal[0], 32); memcpy(pal + 16, (palDark && !shadowLight) ? darkPal[1] : normPal[1], 32);
    memcpy(pal + 32, normPal[2], 32);
    palSafe(0, pal, 48); palPending = FALSE;
    VDP_setEnable(!faded);                                    // tras un fundido la pantalla se enciende en fadeIn()
}

// Abre una puerta: sube por el techo de 8 en 8 px dejando ver el fondo (original: Scroll_Puerta)
void openDoor(const StaticDef* d)
{
    fxPlay(FX_ABRE_PUERTA);
    for (u8 k = 1; k <= d->h; k++)
    {
        for (u8 r = 0; r < d->h; r++)
            for (u8 c = 0; c < d->w; c++)
            {
                u16 e = (r < d->h - k) ? cur->map[(d->row + r + k) * 40 + d->col + c] : cur->rest[d->rest + r * d->w + c];
                VDP_setTileMapXY(BG_B, (e & 0xE000) | (BG_TILE_BASE + (e & 0x1FFF)), d->col + c, d->row + r);
            }
        waitFrames(8);
    }
    taken |= 1UL << d->id;
}

// destello del jefe al recibir un disparo: paleta clara del fondo (TINTAS_FLASH, 3 frames del original). La usa boss.c
static u16 lightenW(u16 w)
{
    u16 r = (w >> 1) & 7, g = (w >> 5) & 7, b = (w >> 9) & 7;
    if (!(r | g | b)) return w;                                   // el negro se mantiene (TINTAS_FLASH conserva la tinta 0)
    r += (8 - r) / 3 + (r ? 1 : 0); g += (8 - g) / 3 + (g ? 1 : 0); b += (8 - b) / 3 + (b ? 1 : 0);
    return (u16)(((b > 7 ? 7 : b) << 9) | ((g > 7 ? 7 : g) << 5) | ((r > 7 ? 7 : r) << 1));
}
void bossFlashPal(bool on)          // paleta clara del fondo (TINTAS_FLASH, 3 frames del original)
{
    if (!on) { applyPal(lightMode == 2); return; }
    // se escribe en el vblank (frameEnd): cambiar la CRAM con el haz dibujando deja puntos de basura en consola
    for (u8 p = 0; p < 2; p++) for (u8 k = 0; k < 16; k++) flashPal[p][k] = lightenW(normPal[p][k]);
    palFlash = TRUE; palPending = TRUE;
}

Sprite *gPortrait = NULL;
bool gameOver = FALSE;      // la partida ha terminado (muerte o final): el bucle principal vuelve al titulo

// sitio libre donde dejar al heroe tras saltar de pantalla (depuracion): prueba varias columnas y cae hasta el primer suelo
static void warpSpawn(s16* px, s16* py)
{
    static const s16 XS[7] = { 150, 100, 200, 60, 250, 20, 290 };
    for (u8 c = 0; c < 7; c++)
    {
        s16 x = XS[c], y = PLAY_TOP;
        if (solidCol(x + HB_L, y, y + HB_H - 1) || solidCol(x + HB_R, y, y + HB_H - 1)) continue;     // empieza dentro de un muro
        while (y + HB_H < PLAY_BOTTOM && !solidRow(y + HB_H, x + HB_L, x + HB_R)) y++;
        if (y + HB_H < PLAY_BOTTOM) { *px = x; *py = y; return; }
    }
    *px = 150; *py = PLAY_TOP;
}

static bool pauseMenu(void)         // TRUE = salir al titulo
{
    bool tm = timing; timing = FALSE;
    const u16 OK = BUTTON_A | BUTTON_B | BUTTON_START;
    u8 sel = 0; u16 prev = 0xFFFF;
    fxPlay(FX_MENU_ESC);
    pauseDraw(sel, TRUE);
    SPR_update();
#ifdef TEST_MAP         // prueba del mapa: la base entera y media cueva visitadas, el mapa se queda abierto
    for (u8 n = 1; n < NUM_SCREENS; n += (n < 33 ? 1 : 2)) mapVisit(n);
    mapShow();
#endif
    for (;;)
    {
        frameEnd();
        u16 j = JOY_readJoypad(JOY_1), edge = j & ~prev; prev = j;
        if (edge & (BUTTON_UP | BUTTON_DOWN)) { sel ^= 1; fxPlay(FX_MENU_OPCION); pauseDraw(sel, FALSE); }
        if (edge & BUTTON_C) { mapShow(); prev = JOY_readJoypad(JOY_1); continue; }
        if (edge & BUTTON_START) { sel = 0; break; }          // ESC del original: siempre CONTINUE
        if (edge & OK) break;
    }
    fxPlay(FX_MENU_ESC);
    hiSave();
    while (JOY_readJoypad(JOY_1) & OK) frameEnd();
    pauseClose();
    timing = tm;
    return sel == 1;
}

// estado de una partida nueva (el original lo inicializa al pulsar fuego en el menu; la puntuacion maxima se conserva)
static void resetGame(void)
{
    taken = 0; suppressed = 0; carried = 0xFF;
    mapReset();
    playSteps = 0; kills = 0; itemsGot = 0; timing = FALSE;
#ifdef TEST_LONGSHOT
    longShot = TRUE;
#else
    longShot = FALSE;
#endif
    score = 0;
    bossReset(); shakeT = 0;
    god = FALSE;
    soundStop();
    gameOver = FALSE;
}

int main(bool hardReset)
{
    VDP_setScreenWidth320();
    msuInit();                  // musica en CD si hay MSU-MD (Mega CD / EverDrive Pro con .cue)
    soundInit();
    hiLoad();
    bestLoad();
    optLoad();
    patchesLoad();              // timbres guardados desde el taller de timbres (easter egg del titulo)
#ifdef TEST_LANG
    opt.lang = TEST_LANG;
#endif
#ifdef TEST_MD
    opt.md = 1;                 // prueba: MODO MD activado
#endif
    ntsc = !IS_PAL_SYSTEM;
    SPR_init();

#if (!defined(TEST_GAME) && !defined(TEST_TITLE)) || defined(TEST_INTRO)
    // al encender: pantalla de carga e intro del original (un boton en la pantalla de carga salta las dos; en la intro, la intro)
    if (!loaderScreen()) introPlay();
    cpcEnd();
#endif

    while (TRUE)        // titulo -> partida -> (game over / final) -> titulo
    {
#if !defined(TEST_GAME) || defined(TEST_TITLE)
    titleScreen();
#endif
    resetGame();
    songPlay(&song_ingame);
    palSafe(32, hero.palette->data, 16);
    hudInit();
    loadScreen(18);     // PANTALLA_INICIO del original
#ifdef TEST_LOADTIME
    {   // mide lo que tarda loadScreen: carga las 49 pantallas de juego y muestra los vblanks totales (x100 / 49 = media por pantalla)
        u32 t0 = vtimer;
        for (u8 n = 1; n <= 49; n++) loadScreen(n);
        u32 dt = vtimer - t0; char b[12];
        loadScreen(18);
        intToStr(dt, b, 1); VDP_drawText("LOAD49:", 1, 27); VDP_drawText(b, 9, 27);
        for (;;) frameEnd();
    }
#endif

    s16 x = 16, y = 136;          // inicio: a la izquierda del todo, bajo el grafico amarillo y negro y sobre el bloque de hielo
    bool flip = FALSE, onGround = FALSE, jumping = FALSE, jumpHeld = FALSE;
    u8 jumpIdx = 0, fallIdx = 0, tick = 0, walkAnim = 0;
    s16 animState = -1;

    u8 flashT = 0;
    u8 fireCd = 0, invuln = 0, hp = HP_MAX;
    u16 deadT = 0;
#ifdef TEST_SCREEN
    loadScreen(TEST_SCREEN); x = TEST_X; y = TEST_Y; hp = HP_MAX;
  #ifdef TEST_BOSS
    bossStart();
   #ifdef TEST_BOSSEND
    bossDying = TRUE;
   #endif
  #endif
  #ifdef TEST_BOMB
    enemiesKill(EN_BOMBONA);     // prueba: destruye la bombona (abre la puerta)
  #endif
  #ifdef TEST_FEET
    enemiesKill(EN_PULPO);
  #endif
  #ifdef TEST_JUMPSTART
    jumping = TRUE; jumpIdx = 0;
  #endif
#endif
#ifdef TEST_INPUT
    hp = 3;
#endif
#ifdef TEST_DIE
    hp = 1;             // prueba de la muerte del heroe (explosion, temblor, GAME OVER)
#endif
    bool dead = FALSE, hudDirty = TRUE;
    Sprite* heroEx = NULL;
    u8 recoil = 0;

    Sprite* spr = SPR_addSprite(&hero, x, y, TILE_ATTR(sprPal, TRUE, FALSE, FALSE));
    SPR_setAutoAnimation(spr, FALSE);
    // retrato del heroe en el panel izquierdo (original: DSPR_PROTA_DISPARO_V en x=3 bytes, y=8)
    Sprite* portrait = SPR_addSprite(&hero, 12, 16, TILE_ATTR(PAL2, TRUE, FALSE, FALSE));
    SPR_setAutoAnimation(portrait, FALSE); SPR_setAnim(portrait, 1); SPR_setFrame(portrait, 3);
    gHeroSpr = spr; gPortrait = portrait;
    SPR_update(); fadeIn();                  // MODO MD: la partida aparece con un fundido
    timing = TRUE;
#ifdef TEST_STATS       // prueba: informe con datos inventados (1:23:45, 37 enemigos, 5 objetos, pantallas 1-30)
    playSteps = 50UL * 5025; kills = 37; itemsGot = 5;
    for (u8 n = 1; n <= 30; n++) mapVisit(n);
    statsScreen(TRUE);
#endif

    while (TRUE)
    {
        u16 j = JOY_readJoypad(JOY_1);
#ifdef TEST_INPUT
        {   // secuencia de prueba (frames): derecha, salto en marcha, izquierda, salto
            static u16 f = 0; f++;
            j = 0;
#ifdef TEST_AIM
            if (f >= 50 && f < 110)  j |= BUTTON_A | BUTTON_UP | BUTTON_RIGHT;   // diagonal derecha
            if (f >= 120 && f < 180) j |= BUTTON_A | BUTTON_UP;                  // vertical
            if (f >= 190 && f < 250) j |= BUTTON_A | BUTTON_UP | BUTTON_LEFT;    // diagonal izquierda
            if (f >= 260 && f < 320) j |= BUTTON_A;                              // horizontal
#elif defined(TEST_WALKR)
            if (f >= 30) j |= BUTTON_RIGHT;
#elif defined(TEST_PAUSE) || defined(TEST_MAP)
            if (f >= 30 && f < 34) j |= BUTTON_START;                      // abre la pausa (al soltar START)
            if (f >= 110 && f < 113) j |= BUTTON_DOWN;                     // baja a EXIT
#elif defined(TEST_FEET)
            if (f >= 30) j |= BUTTON_LEFT;                                       // andar a la izquierda y saltar a intervalos: subir a los pies del pulpo
            if (f >= 30 && (f % 50) < 8) j |= BUTTON_B;
#elif !defined(TEST_SCREEN)
            if (f >= 60 && f < 2000) j |= BUTTON_RIGHT;
            if (f >= 60 && (f % 36) < 4) j |= BUTTON_UP;
#endif
        }
#endif
        // modo depuracion (START activa/desactiva el numero de pantalla): con el numero visible, START + izq/der = pantalla -1/+1,
        // START + arriba/abajo = +10/-10. El heroe aparece sobre el suelo libre mas cercano al centro. A la 50 va a la pantalla final.
        static bool prevStart = FALSE, startUsed = FALSE; static u16 prevRaw = 0;
        bool startNow = (j & BUTTON_START) != 0;
        u16 rawJ = j;
        if (startNow && dbgScreen && !dead)
        {
            u16 edge = j & ~prevRaw; s8 dn = 0;
            if (edge & BUTTON_RIGHT) dn = 1; else if (edge & BUTTON_LEFT) dn = -1; else if (edge & BUTTON_UP) dn = 10; else if (edge & BUTTON_DOWN) dn = -10;
            if (dn)
            {
                startUsed = TRUE;
                s16 n = (s16)curN + dn;
                if (n > 50) n -= 50;
                if (n < 1) n += 50;
                loadScreen((u8)n);
                if (n == 50) endScreen();
                warpSpawn(&x, &y);
                onGround = FALSE; jumping = FALSE; fallIdx = 0; recoil = 0;
            }
            j &= ~(BUTTON_LEFT | BUTTON_RIGHT | BUTTON_UP | BUTTON_DOWN);
        }
        static bool startC = FALSE;
        if (startNow && (j & BUTTON_C)) startC = TRUE;
        if (!startNow)
        {
            if (prevStart && !startUsed)
            {
                if (startC && devMode) { dbgScreen = !dbgScreen; dbgDraw(); }            // START + C: numero de pantalla (depuracion)
                else if (!dead) { if (pauseMenu()) { fadeOut(); gameOver = TRUE; } hudDirty = TRUE; }       // START: pausa
            }
            startUsed = FALSE; startC = FALSE;
        }
        prevStart = startNow; prevRaw = rawJ;
        if (dead || recoil) j = 0;
        bool left  = j & BUTTON_LEFT, right = j & BUTTON_RIGHT;
        static u16 prevJ = 0;
        if (devMode && !startNow && (j & BUTTON_C) && !(prevJ & BUTTON_C))     // boton C: modo invulnerable (para pruebas); con START pulsado es START + C (depuracion)
        {
            god = !god;
            godDraw();
            sfxPick();
        }
        prevJ = j;
        bool fireBtn = j & (opt.swap ? BUTTON_B : BUTTON_A);      // A = disparo (opciones: B)
        bool upBtn   = j & BUTTON_UP;
        bool jumpBtn = (j & (opt.swap ? BUTTON_A : BUTTON_B)) || (opt.upjump && upBtn && !fireBtn);   // B = salto (y arriba, como el original)   // original: disparo tiene prioridad sobre arriba (apuntar)
        bool moving = FALSE;

        // --- horizontal (pixel a pixel) ---
        bool crouch = (j & BUTTON_DOWN) && onGround && !jumping;
        s16 dir = right ? 1 : (left ? -1 : 0);
        if (dir) { flip = (dir < 0); }
        if (crouch) dir = 0;                 // agachado no camina
        // en suelo, disparando: el heroe se queda quieto y apunta (original: estado 'disparando')
        bool aiming = fireBtn && onGround && !jumping && !crouch;
        if (aiming) dir = 0;
        u8 aimMode = 0;                      // 0 horizontal, 1 diagonal, 2 vertical
        if (aiming && upBtn) aimMode = (left || right) ? 1 : 2;
        for (u8 s = 0; s < WALK_SPEED && dir; s++)
        {
            s16 edge = (dir > 0) ? x + HB_R + 1 : x + HB_L - 1;
            if (dir > 0 && edge >= 320) { if (cur->nav[1] >= 0) { loadScreen(cur->nav[1]); x = 0; } break; }
            if (dir < 0 && edge < 0)    { if (cur->nav[0] >= 0) { loadScreen(cur->nav[0]); x = 320 - 24; } break; }
            if (solidCol(edge, y, y + HB_H - 1)) break;
            x += dir; moving = TRUE;
        }

        // --- respingo: 3 pasos de 8 px hacia atras (opuesto a donde mira) ---
        if (recoil && (tick & 1) == 0)
        {
            s16 back = flip ? 1 : -1;
            for (u8 s2 = 0; s2 < 8; s2++)
            {
                s16 edge = (back > 0) ? x + HB_R + 1 : x + HB_L - 1;
                if (solidCol(edge, y, y + HB_H - 1)) break;
                x += back;
            }
            recoil--;
        }

        // --- salto: solo al pulsar estando en suelo ---
        if (jumpBtn && !jumpHeld && onGround) { jumping = TRUE; onGround = FALSE; jumpIdx = 0; fxPlay(FX_SALTO); }
        jumpHeld = jumpBtn;

        // --- vertical: un paso de trayectoria cada 2 frames ---
        if ((++tick & 1) == 0)
        {
            if (jumping)
            {
                for (u8 s = 0; s < JUMP_UP[jumpIdx]; s++)
                {
                    if (y - 1 < PLAY_TOP)
                    {
                        if (cur->nav[2] >= 0) { loadScreen(cur->nav[2]); y = PLAY_BOTTOM - HB_H; break; }
                        break;           // sin salida arriba: no sube mas, pero la trayectoria sigue (como el original)
                    }
                    if (solidRow(y - 1, x + HB_L, x + HB_R)) break;      // techo: se anula la subida, el salto continua (con su pausa)
                    y--;
                }
                if (jumping && ++jumpIdx >= JUMP_LEN) { jumping = FALSE; fallIdx = 0; }
            }
            else
            {
                u8 step = (fallIdx < FALL_LEN) ? FALL_DOWN[fallIdx] : 8;
                bool landed = FALSE;
                for (u8 s = 0; s < step; s++)
                {
                    if (y + HB_H > PLAY_BOTTOM)
                    {
                        if (cur->nav[3] >= 0) { loadScreen(cur->nav[3]); y = PLAY_TOP; break; }
                        landed = TRUE; break;
                    }
                    if (solidRow(y + HB_H, x + HB_L, x + HB_R)) { landed = TRUE; break; }
                    y++;
                }
                if (landed) { if (fallIdx >= 2) fxPlay(FX_ATERRIZAJE); onGround = TRUE; fallIdx = 0; }
                else { onGround = FALSE; if (fallIdx < 255) fallIdx++; }
            }
        }
        // Si pierde el suelo (p. ej. camina fuera de un borde) empieza a caer
        if (onGround && !jumping && !solidRow(y + HB_H, x + HB_L, x + HB_R)) { onGround = FALSE; fallIdx = 0; }
        // tiles mortales: pisarlos, empujar contra ellos al andar o golpearse la cabeza (Puedo_Ir_a_* + CHECK_MUERTE_DESDE del original)
        bool deadTouch = deadRow(y + HB_H, x + HB_L, x + HB_R);
        if (dir) deadTouch = deadTouch || deadCol(dir > 0 ? x + HB_R + 1 : x + HB_L - 1, y, y + HB_H - 1);
        if (jumping) deadTouch = deadTouch || deadRow(y - 1, x + HB_L, x + HB_R);

        // --- disparo ---
        if (fireCd) fireCd--;
        if (fireBtn && !fireCd)
        {
            for (u8 i = 0; i < MAX_BULLETS; i++)
            {
                Bullet* b = &bullets[i];
                if (b->st) continue;
                // direcciones y desplazamientos de salida del original (H Disparo.asm: x en bytes*4 px)
                s16 bvx = flip ? -BULLET_SPEED : BULLET_SPEED, bvy = 0, bx, by;
                if (crouch)            { bx = flip ? x - 4 : x + 20; by = y + 16; }
                else if (aimMode == 1) { bvy = -BULLET_VSPEED; bx = flip ? x - 8 : x + 24; by = y; }
                else if (aimMode == 2) { bvx = 0; bvy = -BULLET_VSPEED; bx = flip ? x + 16 : x; by = y - 10; }
                else                   { bx = flip ? x - 4 : x + 20; by = y + 8; }
                b->st = 1; b->vx = bvx; b->vy = bvy; b->x = bx; b->y = by; b->t = 0;
                b->spr = SPR_addSprite(&bala, b->x, b->y, TILE_ATTR(sprPal, TRUE, FALSE, bvx < 0));
                if (!b->spr) { b->st = 0; break; }                         // sin sprites libres: no sale la bala
                SPR_setAutoAnimation(b->spr, FALSE); SPR_setFrame(b->spr, 0);
                flashT = 8;
                fireCd = FIRE_INTERVAL;
                sfxShot();
                break;
            }
        }
        for (u8 i = 0; i < MAX_BULLETS; i++)
        {
            Bullet* b = &bullets[i];
            if (b->st == 1)
            {
                bool done = FALSE;
                s16 sx = b->vx > 0 ? 1 : (b->vx < 0 ? -1 : 0), sy = b->vy > 0 ? 1 : (b->vy < 0 ? -1 : 0);
                u8 ay = b->vy < 0 ? -b->vy : b->vy;
                for (u8 st = 0; st < BULLET_SPEED && !done; st++)
                {
                    b->x += sx; if (st < ay) b->y += sy;
                    if (b->y + 4 < PLAY_TOP) { done = TRUE; break; }          // por arriba siempre explota (original)
                    if (solidAt(b->x + 4, b->y + 4)) { done = TRUE; break; }
                    if (bossShot(b->x + 4, b->y + 4)) { done = TRUE; break; }          // el ojo del jefe (boss.c)
                    u8 hit = enemiesShot(b->x + 4, b->y + 4);                       // enemigos (enemies.c): 1 tocado, 2 muerto (puntos)
                    if (hit) { done = TRUE; if (hit == 2) hudDirty = TRUE; }
                }
                if (!done && !longShot && ++b->t >= (b->vy ? (b->vx ? SHOT_SHORT_DIAG : SHOT_SHORT_VERT) : SHOT_SHORT)) done = TRUE;   // fin del disparo corto
                if (done) { b->st = 2; b->t = 0; SPR_setFrame(b->spr, 1); }
                else if (b->x < -8 || b->x > 320) { SPR_releaseSprite(b->spr); b->st = 0; }   // sin alcance maximo: hasta el borde
                else SPR_setPosition(b->spr, b->x, b->y);
            }
            else if (b->st == 2)
            {
                if (++b->t >= 12) { SPR_releaseSprite(b->spr); b->st = 0; }
                else SPR_setFrame(b->spr, 1 + b->t / 3);
                if (b->st == 2) SPR_setPosition(b->spr, b->x, b->y);
            }
        }

        // --- objetos y disparadores: zona = el objeto ampliado un tile por lado (asigna_durezas_objeto del original) ---
        if (!dead)
            for (u8 i = 0; i < cur->nSt; i++)
            {
                const StaticDef* st = &cur->st[i];
                if (st->kind == 5 || st->kind == 9) continue;                   // las puertas y los decorados no son zona
                u32 bit = 1UL << st->id;
                if ((taken | suppressed) & bit) continue;
                if (x + HB_R < (st->col - 1) * 8 || x + HB_L > (st->col + st->w + 1) * 8 - 1) continue;
                if (y + HB_H - 1 < st->row * 8 || y > (st->row + st->h) * 8 - 1) continue;
                if (st->kind <= 2)                                              // objetos que se cogen
                {
                    taken |= bit; itemsGot++;
                    restoreStatic(st);
                    if (st->kind == 0) { hp = HP_MAX; hudDirty = TRUE; }       // botiquin: vida completa
                    else if (st->kind == 1) longShot = TRUE;                    // arma (Tommy Gun): disparo largo
                    else { carried = st->id; hudDirty = TRUE; }                 // objeto que se lleva (icono en el HUD)
                    sfxPick();
                }
                else if (st->kind == 3)                                         // generador (ID 5): solo actua si ya se cogio la lata (ID 3)
                {
                    if (taken & (1UL << 3))
                    {
                        taken |= bit; carried = 0xFF; hudDirty = TRUE;         // la gasolina se gasta y vuelve la luz
                        lightRecover();
                        sfxPick();
                    }
                }
                else if (st->kind == 4)                                         // botonera: abre su puerta si ya se cumple la condicion
                {
                    // ID 2 (pantalla 21): hay luz (generador ID 5 hecho) | ID 15 (pantalla 25): valvula puesta (ID 14 hecho)
                    u8 need = (st->id == 2) ? 5 : 14, txt = (st->id == 2) ? 2 : 3;
                    if (taken & (1UL << need))
                    {
                        for (u8 k = 0; k < cur->nSt; k++)
                            if (cur->st[k].kind == 5 && cur->st[k].id == st->aux) openDoor(&cur->st[k]);
                        taken |= bit; restoreStatic(st); sfxPick();
                    }
                    else { showText(TEXTO(txt)); suppressed |= bit; hudDirty = TRUE; }   // sin cumplirse: texto, hasta recargar la pantalla
                }
                else if (st->kind == 7)                                         // valvula rota (ID 14): se cambia si se lleva la valvula buena (ID 11)
                {
                    if (taken & (1UL << 11))
                    {
                        taken |= bit; carried = 0xFF; restoreStatic(st); hudDirty = TRUE; sfxPick();
                    }
                }
                else if (st->kind == 8)                                         // botonera de la pantalla 7: TEXTO_4 (una vez) mientras la puerta ID 8 siga cerrada
                {
                    taken |= bit;
                    if (!(taken & (1UL << 8))) { showText(TEXTO(4)); hudDirty = TRUE; }
                }
                else if (st->kind == 10)                                        // jefe: textos 5 y 6 y lanzamiento de las torretas
                {
                    taken |= bit; showText(TEXTO(5)); showText(TEXTO(6)); hudDirty = TRUE;
                    bossStart();
                }
                else if (st->kind == 6)                                         // zona de texto (una sola vez)
                {
                    taken |= bit; showText(TEXTO(st->aux)); hudDirty = TRUE;
                }
            }

        // --- enemigos (patrulla) y contacto con el heroe ---
        if (invuln) invuln--;
        s8 shotDir = 0;                      // direccion en x de la bala enemiga que le ha dado (0 = no ha sido una bala)
        bool hurt = enemiesUpdate(x, y, crouch, flip, dead, invuln, tick, &shotDir);       // enemies.c: patrulla, disparos y contacto
        hurt = hurt || deadTouch;
        if (hurt && !invuln && !dead && !god)
        {
            invuln = INVULN_BY_DIFF[opt.diff];
            if (hp) hp--;
            fxPlay(FX_IMP_ENEM_PROTA);
            // bala enemiga (desactiva_disparo_mata_cdm de H Disparo.asm): suena tambien FX_imp_disp_prota y el heroe se gira hacia el que dispara,
            // asi el respingo (hacia atras) le empuja en la direccion de la bala
            if (shotDir) { fxPlay(FX_IMP_DISP_PROTA); flip = (shotDir > 0); }
            hudDirty = TRUE;
            if (hp == 0 && !dead)
            {
                dead = TRUE; deadT = 0; timing = FALSE;
                SPR_setVisibility(spr, HIDDEN);
                // original (explota_al_morir): el heroe se sustituye por la explosion grande (x+4, y+4)
                heroEx = SPR_addSprite(&explo2, x + 4, y + 4, TILE_ATTR(sprPal, TRUE, FALSE, FALSE)); fxPlay(FX_EXP_HEROE); fxPlay(FX_EXP_GRANDE);      // explosion del heroe: capa grave larga + la grande
                if (heroEx) SPR_setAutoAnimation(heroEx, FALSE);
            }
            // respingo del original (PATH_RESPINGO): salto corto hacia atras, sin control
            recoil = 3; jumping = TRUE; onGround = FALSE; jumpIdx = 5;
        }
        if (!dead) SPR_setVisibility(spr, (invuln && (invuln & 4)) ? HIDDEN : VISIBLE);
        else
        {
            // original: explosion (7 pasos), 150 frames de temblor de pantalla (registro 13 del CRTC), texto GAME OVER y 250 frames mas
            deadT++;
            if (heroEx)
            {
                if (deadT >= 28) { SPR_releaseSprite(heroEx); heroEx = NULL; }
                else SPR_setFrame(heroEx, EXSEQ[deadT / 4]);
            }
            if (deadT < 150) bgScroll((deadT & 1) ? 4 : 0);        // temblor del fondo (150 pasos del original)
            else if (deadT == 150)
            {
                bgScroll(0);
                for (u8 g = 0; g < 9; g++) hudPut(hud_gameover[g], 16 + g, 14);
            }
            else if (deadT >= 400) { fadeOut(); statsScreen(FALSE); gameOver = TRUE; }                                     // 150 + 250 pasos (original)
        }
        if (hudDirty) { hudUpdate(hp); hudDirty = FALSE; }

        // --- animacion (indices de la hoja: 0-2 andar, 1 quieto, 3 disparo, 4/5 diagonal, 6/7 vertical, 8/9 salto, 10/11 agachado) ---
        static const u8 WALK_SEQ[4] = { 0, 1, 2, 1 };              // DSPR_PROTA_ANDAR del original
        if (flashT) flashT--;
        bool flash = flashT > 0;
        s16 want;
        if (crouch)                want = flash ? 11 : 10;
        else if (!onGround)        want = flash ? 9 : (jumping ? 8 : 9);
        else if (aimMode == 1)     want = flash ? 5 : 4;
        else if (aimMode == 2)     want = flash ? 7 : 6;
        else if (aiming)           want = flash ? 3 : 1;
        else if (moving)           { if ((tick & 7) == 0) walkAnim = (walkAnim + 1) & 3; want = WALK_SEQ[walkAnim]; }
        else                       want = 1;
        if (want != animState)
        {
            animState = want;
            SPR_setAnim(spr, want >> 2); SPR_setFrame(spr, want & 3);
        }
        SPR_setHFlip(spr, flip);
        SPR_setPosition(spr, x, y);

#ifdef TEST_INPUT
        { char b[24]; intToStr(x, b, 3); VDP_drawText(b, 1, 27); intToStr(y, b, 3); VDP_drawText(b, 6, 27); intToStr(hp, b, 1); VDP_drawText(b, 12, 27); intToStr(curN, b, 2); VDP_drawText(b, 16, 27); }
#endif
        bossUpdate(spr, hp);                                                    // jefe: destello y final (boss.c)
        if (gameOver) break;
        if (shakeT && !dead)                                                    // temblor corto al destruir un enemigo grande
        {
            shakeT--;
            bgScroll(shakeT ? ((shakeT & 1) ? 3 : -3) : 0);
        }
        lightUpdate();
        flakesUpdate();
        skyUpdate();
        SPR_update();
        frameEnd();
        if (gameOver) break;
    }
    hiSave();
    }       // fin del bucle titulo/partida
    return 0;
}
