// MODO MD: nieve de sprites en tres capas y cielo con parallax en las pantallas de nieve (sacado de main.c)
#include <genesis.h>
#include "resources.h"
#include "world_data.h"
#include "map_data.h"
#include "title_data.h"
#include "sound.h"
#include "game.h"
#include "play.h"
#include "sky_data.h"

// ---------------- MODO MD: nieve que cae en tres capas (parallax) en las pantallas de nieve ----------------
// Sustituye al parpadeo de tintas del original: el cielo queda quieto (tintas 2-13 a negro) y caen copos solo dentro del cielo nevado de
// cada columna (snowSky, la zona que anima el original), no por donde anda el heroe. Capas: lejana (puntos lentos), media y cercana (copos
// grandes, rapidos y con vaiven). Van con la paleta de sprites (blanco = 1).
#define NFLAKES 40
#define NFAR 16
#define NMID 14
static Sprite* flake[NFLAKES];
static s16 flX[NFLAKES], flY[NFLAKES];         // posicion en 1/16 px
static u8 flPh[NFLAKES];
static bool flOn = FALSE;
void flakesStop(void)
{
    for (u8 i = 0; i < NFLAKES; i++) if (flake[i]) { SPR_releaseSprite(flake[i]); flake[i] = NULL; }
    flOn = FALSE;
}
static bool flakeSpawn(u8 i, bool anywhere)     // columna con cielo al azar; arriba del todo o (al empezar) a cualquier altura
{
    for (u8 tries = 0; tries < 16; tries++)
    {
        u16 x = random() % 320;
        const u8* sk = snowSky[curN][x >> 3];
        if (sk[1] <= sk[0]) continue;
        u16 y0 = sk[0] * 8, y1 = sk[1] * 8 - 4;
        flX[i] = x << 4;
        flY[i] = (anywhere ? y0 + random() % (y1 - y0) : y0 - (random() & 7)) << 4;
        return TRUE;
    }
    return FALSE;
}
void flakesStart(void)
{
    for (u8 i = 0; i < NFLAKES; i++)
    {
        flake[i] = NULL;
        if (!flakeSpawn(i, TRUE)) continue;
        flPh[i] = random() & 63;
        flake[i] = SPR_addSprite(&snow, flX[i] >> 4, flY[i] >> 4, TILE_ATTR(sprPal, TRUE, FALSE, FALSE));
        if (flake[i]) { SPR_setAutoAnimation(flake[i], FALSE); SPR_setFrame(flake[i], i < NFAR + NMID ? 1 : 0); }
    }
    flOn = TRUE;
}
void flakesUpdate(void)
{
    if (!flOn) return;
    for (u8 i = 0; i < NFLAKES; i++)
    {
        if (!flake[i]) continue;
        u8 layer = i < NFAR ? 0 : i < NFAR + NMID ? 1 : 2;
        static const u8 VY[3] = { 7, 13, 22 }, SW[3] = { 2, 4, 7 }, WIND[3] = { 1, 2, 3 };
        flPh[i]++;
        flY[i] += VY[layer];                                                       // 0,4 / 0,8 / 1,4 px por paso
        flX[i] += SW[layer] * (((flPh[i] >> 4) & 1) ? 1 : -1) - WIND[layer];      // vaiven y viento suave hacia la izquierda
        if (flX[i] < 0) flX[i] += 320 << 4;
        const u8* sk = snowSky[curN][(flX[i] >> 7) % 40];
        if (sk[1] <= sk[0] || (flY[i] >> 4) >= sk[1] * 8 - 4) flakeSpawn(i, FALSE);      // fuera del cielo nevado: vuelve a caer desde arriba
        SPR_setPosition(flake[i], flX[i] >> 4, flY[i] >> 4);
    }
}

// ---------------- MODO MD: cielo con parallax en las pantallas de nieve ----------------
// El cielo negro del MODO MD lleva montanas nevadas al fondo y nubes (tools/export_md_sky.py, colores en los indices 2-13 de PAL1, que ahi
// solo usa el cielo). El plano B pasa a desplazarse por filas de 8 px (HSCROLL_TILE): las montanas quedan fijas y las nubes van con el viento
// de izquierda a derecha, las cercanas mas deprisa que las lejanas (el heroe no las mueve). El escenario no se mueve. Los temblores del
// fondo van por bgScroll, que suma el temblor a todas las filas.
#define SKY_TILE_BASE (BG_TILE_BASE + 160 + MAP_NTILES)       // despues del mapa de la pausa (y antes de los tiles de sprites)
static bool skyOn = FALSE;
static u8 skyLayer[28];                                       // capa de cada fila del plano B: 0 nada, 1 montanas, 2 nubes lejanas, 3 nubes cercanas
static u16 skyT = 0;
s16 bgShakeX = 0;
static void skyApply(TransferMethod tm)     // tm: DMA_QUEUE en el juego (se aplica en el vblank); CPU al cargar la pantalla (apagada)
{
    static s16 v[28];                                                   // estatico: la DMA del vblank lo lee despues
    const s16 off[4] = { 0, 0, (s16) (skyT >> 4), (s16) (skyT >> 3) };      // nada, montanas fijas, nubes lejanas (~3 px/s), cercanas (~6 px/s)
    for (u8 r = 0; r < 28; r++) v[r] = off[skyLayer[r]] + bgShakeX;
    VDP_setHorizontalScrollTile(BG_B, 0, v, 28, tm);
}
static bool skyCell(u8 c, u8 r)                // celda de cielo liso: el tile solo usa las tintas 1-13 de PAL1 (1 = negro; la cresta de nieve blanca usa la 14 y la 15)
{
    u16 m = cur->map[r * 40 + c];
    if (!(m & 0x2000)) return FALSE;
    const u32* t = cur->tiles[m & 0x7FF];
    for (u8 y = 0; y < 8; y++)
        for (u8 k = 0; k < 8; k++) { u8 v = (t[y] >> (k * 4)) & 15; if (v < 1 || v > 13) return FALSE; }
    return TRUE;
}
static void skyRow(u8 r, const u8* cells, u8 shift)
{
    u16 m[64];
    for (u8 c = 0; c < 64; c++) m[c] = cells[(c + shift) & 63];
    VDP_setTileMapDataRectEx(BG_B, m, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, SKY_TILE_BASE), 0, r, 64, 1, 64, CPU);
}
bool skyStart(void)
{
    // filas que se desplazan: las de arriba en las que las 40 columnas son cielo liso (debajo empieza la cresta de nieve, que no se mueve)
    u8 top = 6, bot = 6;
    while (bot < 24) { bool all = TRUE; for (u8 c = 0; c < 40 && all; c++) all = skyCell(c, bot); if (!all) break; bot++; }
    if (bot < top + SKY_MOUNT_ROWS + 1) return FALSE;
    VDP_loadTileData((const u32*) sky_tiles, SKY_TILE_BASE, SKY_NTILES, DMA);
    static const u8 blank[64] = { 0 };
    u8 k = bot - top - SKY_MOUNT_ROWS;                                  // filas para nubes encima de las montanas
    memset(skyLayer, 0, sizeof(skyLayer));
    for (u8 r = top; r < bot; r++) { skyLayer[r] = 2; skyRow(r, blank, 0); }
    for (u8 i = 0; i < SKY_MOUNT_ROWS; i++) { skyLayer[bot - SKY_MOUNT_ROWS + i] = 1; skyRow(bot - SKY_MOUNT_ROWS + i, sky_mount[i], 0); }
    if (k == 1) skyRow(top, sky_cloud[1], 0);                           // cielo bajo: solo la mitad de abajo de las nubes
    else { u8 r0 = k >= 3 ? top + 1 : top; skyRow(r0, sky_cloud[0], 0); skyRow(r0 + 1, sky_cloud[1], 0); }
    if (k >= 6)                                                         // cielo alto: otra banda de nubes, mas cerca (mas abajo y mas rapida)
    {
        u8 r0 = bot - SKY_MOUNT_ROWS - 2;
        skyLayer[r0] = skyLayer[r0 + 1] = 3;
        skyRow(r0, sky_cloud[0], 29); skyRow(r0 + 1, sky_cloud[1], 29);
    }
    // filas de la cresta (debajo, sin desplazar): el cielo que queda entre los picos de nieve pasa a negro (las tintas 2-13 son ahora las del cielo nuevo)
    u8 slots = 0; u16 seen[48];
    for (u8 r = bot; r < 24; r++)
        for (u8 c = 0; c < 40; c++)
        {
            u16 m = cur->map[r * 40 + c];
            if (!(m & 0x2000)) continue;
            const u32* t = cur->tiles[m & 0x7FF];
            u32 fix[8]; bool chg = FALSE;
            for (u8 y = 0; y < 8; y++)
            {
                fix[y] = t[y];
                for (u8 b = 0; b < 8; b++) { u8 v = (t[y] >> (b * 4)) & 15; if (v >= 2 && v <= 13) { fix[y] = (fix[y] & ~(15UL << (b * 4))) | (1UL << (b * 4)); chg = TRUE; } }
            }
            if (!chg) continue;
            u8 j = 0; while (j < slots && seen[j] != (m & 0x7FF)) j++;
            if (j == slots)
            {
                if (slots >= 48) continue;
                seen[slots++] = m & 0x7FF;
                VDP_loadTileData(fix, SKY_TILE_BASE + SKY_NTILES + j, 1, CPU);
            }
            VDP_setTileMapXY(BG_B, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, SKY_TILE_BASE + SKY_NTILES + j), c, r);
        }
    skyOn = TRUE; skyT = 0;
    VDP_setScrollingMode(HSCROLL_TILE, VSCROLL_PLANE);
    static s16 z[28];
    VDP_setHorizontalScrollTile(BG_A, 0, z, 28, CPU);
    skyApply(CPU);                         // ya: si se esperase al vblank, el primer fotograma saldria con las filas descolocadas (basura)
    return TRUE;
}
void skyStop(void)
{
    if (!skyOn) return;
    skyOn = FALSE;
    VDP_setScrollingMode(HSCROLL_PLANE, VSCROLL_PLANE);
    VDP_setHorizontalScroll(BG_A, 0); VDP_setHorizontalScroll(BG_B, bgShakeX);
}
void skyUpdate(void)
{
    if (!skyOn) return;
    skyT++;
    skyApply(DMA_QUEUE);
}
void bgScroll(s16 v)                    // desplazamiento horizontal del fondo (temblores): con el cielo, en todas las filas
{
    bgShakeX = v;
    if (skyOn) skyApply(DMA_QUEUE); else VDP_setHorizontalScroll(BG_B, v);
}

