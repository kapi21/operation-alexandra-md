// Mapa de la pausa (version MD) y pantallas visitadas (sacado de main.c)
#include <genesis.h>
#include "resources.h"
#include "world_data.h"
#include "map_data.h"
#include "title_data.h"
#include "sound.h"
#include "game.h"
#include "play.h"

static u8 visited[(NUM_SCREENS + 7) / 8];
void mapVisit(u8 n) { visited[n >> 3] |= 1 << (n & 7); }
bool mapSeen(u8 n) { return visited[n >> 3] & (1 << (n & 7)); }
void mapReset(void) { memset(visited, 0, sizeof(visited)); }

// ---------------- mapa (version MD: boton C en la pausa) ----------------
// Las 49 pantallas en miniatura (32x16, tools/export_md_map.py) en el plano A sobre la zona de juego; las no visitadas no se ven.
// Mientras dura: los sprites del juego ocultos (SPR_clear; vuelven con SPR_update), PAL0/PAL1 = paletas del mapa, sin modo sombra,
// y los tiles del mapa ocupan la fuente del titulo (se recarga al cerrar). La pantalla actual lleva un marco amarillo que parpadea
// (un sprite escrito directamente en la tabla de la VDP, sin pasar por el motor de sprites).
#define MAP_TILE_BASE (BG_TILE_BASE + 160)
#define MAP_ROW0 6                       // la zona de juego empieza en la fila 6 (y = 48)
static u16 mapBuf[20 * 40];
static u16 mapMark[4];
static void mapMarker(bool on)
{
    u8 c = mapPos[curN][0], r = mapPos[curN][1];
    mapMark[0] = on && c != 255 ? 128 + MAP_ROW0 * 8 + r * 16 : 0;
    mapMark[1] = SPRITE_SIZE(4, 2) << 8;                     // enlace 0: unico sprite
    mapMark[2] = TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, MAP_TILE_BASE + MAP_FRAME_TILE);
    mapMark[3] = 128 + c * 32;
    DMA_doDma(DMA_VRAM, mapMark, VDP_SPRITE_TABLE, 4, 2);
}
void mapShow(void)
{
    u16 savePal[32]; PAL_getColors(0, savePal, 32);
    bool sh = shOn;
    SPR_clear();
    for (u16 i = 0; i < 20 * 40; i++) mapBuf[i] = TILE_ATTR(PAL0, TRUE, FALSE, FALSE);         // tile 0 = negro liso
    for (u8 n = 0; n < NUM_SCREENS; n++)
    {
        if (mapPos[n][0] == 255 || !mapSeen(n)) continue;
        u16* d = &mapBuf[mapPos[n][1] * 2 * 40 + mapPos[n][0] * 4];
        for (u8 k = 0; k < 8; k++) d[(k >> 2) * 40 + (k & 3)] = mapCell[n][k] | TILE_ATTR(0, TRUE, FALSE, FALSE);
    }
    frameEnd();
    VDP_loadTileData((const u32*) map_tiles, MAP_TILE_BASE, MAP_NTILES, DMA);
    VDP_setTileMapDataRectEx(BG_A, mapBuf, MAP_TILE_BASE, 0, MAP_ROW0, 40, 20, 40, CPU);
    mapOn = TRUE;
    frameEnd();
    shadowSet(FALSE);
    PAL_setColors(0, map_pal[0], 32, CPU);
    fxPlay(FX_MENU_OPCION);
    u16 prev = 0xFFFF; u8 t = 0;
    for (;;)
    {
        frameEnd();
        mapMarker(t < 20);                // justo tras el vblank
        if (++t >= 32) t = 0;
        u16 j = JOY_readJoypad(JOY_1), edge = j & ~prev; prev = j;
#if defined(TEST_MAPCLOSE)
        { static u16 tf = 0; if (++tf == 120) break; }        // prueba: el mapa se cierra solo (debe volver la pantalla de juego)
#elif !defined(TEST_MAP)
        if (edge & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START)) break;
#endif
    }
    fxPlay(FX_MENU_OPCION);
    while (JOY_readJoypad(JOY_1) & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START)) frameEnd();
    mapMarker(FALSE);
    VDP_clearTileMapRect(BG_A, 0, MAP_ROW0, 40, 20);
    frameEnd();
    PAL_setColors(0, savePal, 32, CPU);
    shadowSet(sh);
    mapOn = FALSE;
    VDP_loadTileData((const u32*) title_tiles, MAP_TILE_BASE, TITLE_NTILES, DMA);     // la fuente del titulo (GAME OVER)
    SPR_update();
}

