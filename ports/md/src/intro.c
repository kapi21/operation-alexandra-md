#include <genesis.h>
#include "intro_data.h"
#include "kap_data.h"
#include "title_data.h"
#include "sound.h"
#include "game.h"
#include "intro.h"

// ---------------- pantalla de carga e intro del original (disco: LOADERSP.SCR y DISC.BIN; tools/export_md_intro.py) ----------------
// La pantalla del CPC (40x25 celdas) va en las filas 1..25 del plano B (con prioridad) y desplazamiento vertical de 4 px (centrada).
// Indice de color = tinta del CPC. Fuera de esa zona (y en el overscan) se ve el color de fondo = PAL1[1] = borde.
#define CPC_BASE    TILE_USER_INDEX
static bool anyPress(u16* prev)               // flanco de A/B/C/START
{
    u16 j = JOY_readJoypad(JOY_1), e = j & ~*prev; *prev = j;
    return (e & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START)) != 0;
}
// La tinta 0 es transparente en los tiles (indice 0): debajo, en el plano A, la zona de la pantalla CPC es un tile liso con PAL1[2] = color de la
// tinta 0, y el plano B (la imagen) va con prioridad encima. Fuera de esa zona (y en el overscan) se ve el color de fondo = PAL1[1] = borde.
static void cpcPlane(u16 ntiles)
{
    static const u32 solid[8] = { 0x22222222, 0x22222222, 0x22222222, 0x22222222, 0x22222222, 0x22222222, 0x22222222, 0x22222222 };
    VDP_loadTileData(solid, CPC_BASE + ntiles, 1, CPU);
    VDP_clearPlane(BG_A, TRUE); VDP_clearPlane(BG_B, TRUE);
    for (u8 r = 1; r <= 25; r++)
        for (u8 c = 0; c < 40; c++)
        {
            VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, CPC_BASE + ntiles), c, r);
            VDP_setTileMapXY(BG_B, TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, CPC_BASE), c, r);
        }
    VDP_setVerticalScroll(BG_B, -4); VDP_setVerticalScroll(BG_A, -4);
    VDP_setBackgroundColor(16 + 1);
}
static void cpcPal(const u16* p17)            // 16 tintas + borde (en el vblank: justo tras frameEnd)
{
    PAL_setColors(0, p17, 16, CPU);
    PAL_setColor(16 + 1, p17[16]); PAL_setColor(16 + 2, p17[0]);
}
static void cpcBlack(void) { static const u16 z[17] = { 0 }; cpcPal(z); }

// Logo de KAPITOSTES encima del recuadro de 4MHz (abajo a la izquierda, x 8..73, y 180..207): 36x27 px en dos sprites (4x4 tiles + 1x4)
// con prioridad, para que quede sobre la imagen (plano B con prioridad). Tiles detras de la fuente del titulo; colores en PAL3.
#define KAPL_X 23
#define KAPL_Y 151
static u16 kaplSpr[8];                  // estatico: la DMA lo lee de la RAM
static void loaderLogo(bool on, u16 base)
{
    memset(kaplSpr, 0, sizeof(kaplSpr));        // apagado: y = 0 (fuera de la pantalla) y enlace 0 (fin de la lista)
    if (on)
    {
        VDP_loadTileData((const u32*) kapl_tiles, base, KAPL_NTILES, CPU);
        PAL_setPalette(PAL3, kapl_pal, CPU);
        kaplSpr[0] = 128 + KAPL_Y; kaplSpr[1] = (SPRITE_SIZE(4, 4) << 8) | 1; kaplSpr[2] = TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, base); kaplSpr[3] = 128 + KAPL_X;
        kaplSpr[4] = 128 + KAPL_Y; kaplSpr[5] = SPRITE_SIZE(1, 4) << 8;     kaplSpr[6] = TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, base + 16); kaplSpr[7] = 128 + KAPL_X + 32;
    }
    DMA_doDma(DMA_VRAM, kaplSpr, VDP_SPRITE_TABLE, 8, 2);
}

bool loaderScreen(void)                 // TRUE si se pulso un boton (salta tambien la intro)
{
    VDP_setEnable(FALSE);
    cpcBlack();
    VDP_loadTileData((const u32*) ld_tiles, CPC_BASE, LD_NTILES, DMA);
    cpcPlane(LD_NTILES);
    VDP_setTileMapDataRectEx(BG_B, ld_map, TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, CPC_BASE), 0, 1, 40, 25, 40, CPU);
    titleBase = CPC_BASE + LD_NTILES + 1;
    VDP_loadTileData((const u32*) title_tiles, titleBase, TITLE_NTILES, CPU);
    PAL_setPalette(PAL2, title_pal, CPU);
    titleText("MD VERSION KAPITOSTES 2026", 7, 26, 3);         // bajo la imagen, en el borde (fila 26 = lineas 212-219)
    loaderLogo(TRUE, titleBase + TITLE_NTILES);
    cpcPal(ld_pal);
    VDP_setEnable(TRUE);
    u16 prev = 0xFFFF;
    bool skip = FALSE;
    for (u16 f = 0; f < 250 && !skip; f++)     // ~5 s (el original la muestra mientras carga el juego)
    {
        frameEnd();
        skip = anyPress(&prev);
    }
    frameEnd(); loaderLogo(FALSE, 0);          // fuera el logo antes de la intro (sus tiles reutilizan esa zona)
    return skip;
}

void introPlay(void)                   // pelicula grabada de la intro: cambios de celdas y de paleta por fotograma + su musica
{
    frameEnd(); cpcBlack();
    VDP_setEnable(FALSE);
    VDP_loadTileData((const u32*) in_tiles, CPC_BASE, IN_NTILES, DMA);
    cpcPlane(IN_NTILES);
    VDP_setEnable(TRUE);
    songPlay(&song_intro);
    // Como el original (#16B8 escribe, #166F espera): A/B/C mientras se escribe un texto lo termina de golpe; en la espera con el triangulo
    // pasa a la pagina siguiente. START sale de la intro. La musica sigue sonando seguida; los chasquidos van ligados al fotograma.
    u16 prev = 0xFFFF, p = 0;
    for (u16 f = 0; f < IN_FRAMES; f++)
    {
        frameEnd();
        while (p < IN_NPALS && in_palf[p] <= f) cpcPal(in_pals[p++]);
        soundClick(&in_click[3 * f]);
        u16 to = f + 1;                                   // aplicar los cambios hasta este fotograma (sin incluirlo)
        u16 j = JOY_readJoypad(JOY_1), e = j & ~prev; prev = j;
        if (e & BUTTON_START) break;
        if (e & (BUTTON_A | BUTTON_B | BUTTON_C))
            for (u8 k = 0; k < IN_NPAGES; k++)
            {
                if (f >= in_pages[k][0] && f < in_pages[k][1]) { to = in_pages[k][1]; break; }      // escribiendo: texto completo
                if (f >= in_pages[k][1] && f < in_pages[k][2]) { to = in_pages[k][2]; break; }      // esperando: pagina siguiente
            }
        for (u16 k = in_fev[f]; k < in_fev[to]; k++)
        {
            u16 cell = in_ev[2 * k];
            VDP_setTileMapXY(BG_B, TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, CPC_BASE + in_ev[2 * k + 1]), cell % 40, 1 + cell / 40);
        }
        f = to - 1;
    }
    soundStop();
}

void cpcEnd(void)                      // deja el VDP como lo espera el juego
{
    frameEnd(); cpcBlack();
    VDP_clearPlane(BG_A, TRUE); VDP_clearPlane(BG_B, TRUE);
    VDP_setVerticalScroll(BG_B, 0); VDP_setVerticalScroll(BG_A, 0);
    VDP_setBackgroundColor(0);
}

