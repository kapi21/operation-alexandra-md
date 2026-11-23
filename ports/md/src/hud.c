// HUD del juego, textos del protagonista y panel de la pausa (sacado de main.c)
#include <genesis.h>
#include "hud_data.h"
#include "lang_data.h"
#include "sound.h"
#include "game.h"
#include "play.h"

// ---------------- HUD (original: tileset1 + supertiles hud_*, plano A, PAL3) ----------------
static const u8 BARRA_VIDA[HP_MAX] = { 0, 0, 0, 1, 1, 1, 1, 2, 2, 2 };   // Barra_vida: rojo, ambar, verde

void hudPut(u16 tile, u16 x, u16 y)
{
    VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, HUD_TILE_BASE + tile), x, y);      // prioridad: no le afecta la sombra del MODO MD
}

void hudLabel(void)              // rotulo de la barra de vida en el idioma elegido (HEALTH / SALUD / SANTE), con huecos hasta 6 casillas
{
    const char* t = TX(T_HEALTH); u8 i = 0;
    for (; t[i] && i < 6; i++) hudPut(hud_font_pur[t[i] - 32], 5 + i, 2);
    for (; i < 6; i++) hudPut(hud_font_pur[0], 5 + i, 2);
}

void hudInit(void)
{
    PAL_setPalette(PAL3, hud_pal, DMA);
    VDP_loadTileData((const u32*) hud_tiles, HUD_TILE_BASE, HUD_NTILES, DMA);
    for (u16 r = 0; r < HUD_ROWS; r++)
        for (u16 c = 0; c < HUD_COLS; c++) hudPut(hud_map[r * HUD_COLS + c], c, r + 1);   // fila original r -> fila MD r+1
    hudLabel();
}

void hudNumber(u32 v, const u16* digits, u16 row)
{
    for (s8 i = 3; i >= 0; i--) { hudPut(digits[v % 10], 27 + i, row); v /= 10; }
}

void hudUpdate(u8 hp)
{
    for (u8 i = 0; i < HP_MAX; i++)
    {
        bool on = i < hp;
        hudPut(on ? hud_bar_top[BARRA_VIDA[i]] : hud_empty[0], 5 + i, 3);
        hudPut(on ? hud_bar_bot[BARRA_VIDA[i]] : hud_empty[1], 5 + i, 4);
    }
    hudNumber(hiScore, hud_dig_pur, 2);
    hudNumber(score, hud_dig_red, 3);
    // objeto que lleva: cuadro libre de la derecha (original: stile en fila 1, col 36 -> aqui filas 2-3, cols 36-37)
    const u16* ic = (carried == 3) ? hud_icon_lata : (carried == 11) ? hud_icon_valvula : NULL;
    for (u8 k = 0; k < 4; k++)
        hudPut(ic ? ic[k] : hud_map[(1 + k / 2) * HUD_COLS + 36 + (k & 1)], 36 + (k & 1), 2 + k / 2);
}

// modo depuracion (START): muestra el numero de pantalla (2 digitos, fuente roja) en la fila 4 del HUD, cols 34-35
bool dbgScreen = FALSE;
void dbgDraw(void)
{
    for (u8 k = 0; k < 2; k++)
    {
        u16 t = dbgScreen ? hud_font['0' - 32 + (k ? curN % 10 : curN / 10)] : hud_map[3 * HUD_COLS + 34 + k];
        hudPut(t, 34 + k, 4);
    }
}
bool god = FALSE;               // boton C: modo invulnerable (pruebas); se reinicia en cada partida
void godDraw(void) { hudPut(god ? hud_font['G' - 32] : hud_map[3 * HUD_COLS + 37], 37, 4); }

// ---------------- textos del protagonista (original: Pinta_HUD_Texto + Espera_HUD_Tecla) ----------------
// El texto sustituye la zona central del HUD (cols 5..38) por el panel de relleno, escribe 3 lineas letra a letra
// (2 frames por letra, 25 tras . : , ! ?) con un chasquido por letra, y espera a que se pulse una tecla (triangulo parpadeante).
void waitFrames(u8 n) { while (n--) frameEnd(); }

void hudPanel(bool fill)         // fill: panel liso de texto; si no, restaura los marcos originales (cols 5..38)
{
    for (u8 r = 0; r < HUD_ROWS; r++)
        for (u8 c = 5; c <= 38; c++)
            hudPut(hud_map[r * HUD_COLS + (fill ? 2 : c)], c, r + 1);
    if (!fill) { hudLabel(); if (dbgScreen) dbgDraw(); if (god) godDraw(); }     // el marco original las borra: volver a pintar las marcas de depuracion
}

void showText(u16 id)               // id = TEXTO(n): 3 lineas del idioma elegido
{
    hudPanel(TRUE);
    for (u8 l = 0; l < 3; l++)
    {
        const char* s = TX(id + l);
        for (u8 i = 0; s[i]; i++)
        {
            char ch = s[i];
            hudPut(hud_font[ch - 32], 5 + i, 2 + l);
            if (ch != ' ') fxPlay(FX_TEXTO);                       // un chasquido por letra
            waitFrames(2);
            if (ch == '.' || ch == ':' || ch == ',' || ch == '!' || ch == '?') waitFrames(23);   // pausa en silencio (25 frames en total)
        }
    }
    // espera una tecla con el triangulo parpadeando (original: fila 3, col 38)
#ifdef TEST_NOWAIT
    waitFrames(30);
    hudPanel(FALSE);
    return;
#endif
    while (JOY_readJoypad(JOY_1) & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START)) frameEnd();
    u8 t = 0;
    while (!(JOY_readJoypad(JOY_1) & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START)))
    {
        hudPut((t & 16) ? hud_map[3 * HUD_COLS + 2] : hud_tri[0], 38, 4);
        t++; frameEnd();
    }
    while (JOY_readJoypad(JOY_1) & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START)) frameEnd();
    hudPanel(FALSE);
}

// ---------------- pausa (original: Pinta_HUD_Input_Fin, menu PAUSE / CONTINUE / EXIT en el HUD) ----------------
// Como el original: todo el HUD es un unico panel (marco izquierdo + relleno hasta la col 37, sin retrato), PAUSE en morado en (fila 1, col 11)
// y las opciones en (filas 2-3, col 18): la elegida en COLOR_ROJO2 con el triangulo delante, la otra en COLOR_ROJO1. Filas MD = filas del original + 1.
static void pauseWord(const char* s, const u16* font, u8 col, u8 row)     // font: hud_font_pur, hud_font_r1 o hud_font (rojo2)
{
    for (u8 i = 0; s[i]; i++) hudPut(font[s[i] - 32], col + i, row);
}
void pauseDraw(u8 sel, bool full)
{
    if (full)
    {
        if (gPortrait) SPR_setVisibility(gPortrait, HIDDEN);
        for (u8 r = 0; r < HUD_ROWS; r++)
            for (u8 c = 2; c <= 37; c++) hudPut(hud_map[r * HUD_COLS + 2], c, r + 1);       // relleno (Pinta_Relleno_HUD x18 desde la col 2)
        pauseWord(TX(T_PAUSE), hud_font_pur, 11, 2);
        pauseWord(TX(T_MAPHINT), hud_font_r1, 11, 4);
    }
    for (u8 c = 18; c < 30; c++) { hudPut(hud_map[1 * HUD_COLS + 2], c, 3); hudPut(hud_map[1 * HUD_COLS + 2], c, 4); }
    pauseWord(TX(T_CONTINUE), sel == 0 ? hud_font : hud_font_r1, 18, 3);
    pauseWord(TX(T_EXIT), sel == 1 ? hud_font : hud_font_r1, 18, 4);
    for (u8 k = 0; k < 2; k++) hudPut(sel == k ? hud_tri[0] : hud_map[1 * HUD_COLS + 2], 17, 3 + k);
}
void pauseClose(void)              // vuelve el HUD de juego (Pinta_HUD_Juego)
{
    for (u8 r = 0; r < HUD_ROWS; r++)
        for (u8 c = 0; c < HUD_COLS; c++) hudPut(hud_map[r * HUD_COLS + c], c, r + 1);
    hudLabel();
    if (gPortrait) SPR_setVisibility(gPortrait, VISIBLE);
    if (dbgScreen) dbgDraw();
    if (god) godDraw();
}
