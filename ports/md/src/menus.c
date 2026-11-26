// Menus y pantallas fuera de la partida: titulo, opciones, creditos, presentacion de personajes, rodillo final y estadisticas
#include <genesis.h>
#include "resources.h"
#include "hud_data.h"
#include "world_data.h"
#include "title_data.h"
#include "lang_data.h"
#include "map_data.h"
#include "sound.h"
#include "sound_data.h"
#include "intro.h"
#include "intro_data.h"
#include "kap_data.h"
#include "game.h"
#include "test.h"
// ---------------- pantalla de titulo (original: PANTALLA_MENU, Ppal.asm inicio_menu + Pinta_texto_Menu) ----------------
// Pantalla 0 (logo, sin HUD) con textos de colores en el plano A (fuentes de title_data en PAL2: 0 verde, 1 morado, 2 rojo1, 3 rojo2).
u16 titleBase = TITLE_TILE_BASE;      // la pantalla de carga carga la fuente en otro sitio
void titleText(const char* t, u8 col, u8 row, u8 color)
{
    for (u8 i = 0; t[i]; i++)
    {
        u8 k = title_cmap[(u8) t[i] & 127];
        if (k == 0xFF) continue;
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL2, FALSE, FALSE, FALSE, titleBase + title_font[color][k]), col + i, row);
    }
}
static void titleNumber(u32 v, u8 col, u8 row, u8 color)      // 4 digitos + "00" fijos (puntuacion en unidades de 100)
{
    char b[8]; for (s8 i = 3; i >= 0; i--) { b[(u8)i] = '0' + v % 10; v /= 10; } b[4] = '0'; b[5] = '0'; b[6] = 0;
    titleText(b, col, row, color);
}
static void titleGfx(void);
static void titleBlack(void)               // fuente del titulo sobre fondo negro, sin que se llegue a ver el fondo del titulo
{
    bool f = faded; faded = TRUE;          // loadScreen deja la pantalla apagada
    titleGfx(); VDP_clearPlane(BG_B, TRUE);
    faded = f;
    if (!f) VDP_setEnable(TRUE);
}
static void titleRow(u8 row) { VDP_clearTileMapRect(BG_A, 0, row, 40, 1); }      // borra una fila de texto (se ve el fondo)
static void titleCenter(const char* t, u8 row, u8 color) { titleText(t, (40 - strlen(t)) / 2, row, color); }

// fondo del titulo (pantalla 0) y su fuente
static void titleGfx(void)
{
    clearActors(); SPR_update();
    SPR_reset(); gHeroSpr = NULL; gPortrait = NULL;
    loadScreen(0);
    VDP_clearPlane(BG_A, TRUE);
    palSafe(32, title_pal, 16);
    titleBase = TITLE_TILE_BASE;
    VDP_loadTileData((const u32*) title_tiles, TITLE_TILE_BASE, TITLE_NTILES, CPU);
    VDP_setHorizontalScroll(BG_B, 0);
}

// Menu del estilo de la pausa: la opcion elegida en rojo2 con el triangulo delante, las demas en rojo1
static void menuArrow(u8 col, u8 row, bool on)
{
    VDP_setTileMapXY(BG_A, on ? TILE_ATTR_FULL(PAL2, FALSE, FALSE, FALSE, titleBase + title_tri) : 0, col, row);
}
static void menuItem(const char* t, u8 col, u8 row, bool sel)
{
    menuArrow(col - 2, row, sel);
    titleText(t, col, row, sel ? C_RED2 : C_RED1);
}
// Logos del fondo del titulo (pantalla 0): el de 4MHz esta en el plano B, filas 20-21, columnas 25-29 (34x14 px: x 200..233, y 160..173).
// En las opciones se quita; en los creditos va el de KAPITOSTES en el lado contrario (espejo: columnas 12-14, x 96..119), en PAL3.
#define KAP_TILE_BASE (TITLE_TILE_BASE + TITLE_NTILES)
static void logo4mhzHide(void) { VDP_clearTileMapRect(BG_B, 25, 20, 5, 2); }
static void logoKapShow(void)
{
    VDP_loadTileData((const u32*) kap_tiles, KAP_TILE_BASE, KAP_NTILES, CPU);
    palSafe(48, kap_pal, 16);
    for (u8 r = 0; r < KAP_H; r++)
        for (u8 c = 0; c < KAP_W; c++)
            VDP_setTileMapXY(BG_B, TILE_ATTR_FULL(PAL3, FALSE, FALSE, FALSE, KAP_TILE_BASE + r * KAP_W + c), 12 + c, 20 + r);
}
static void waitRelease(void) { while (JOY_readJoypad(JOY_1) & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START)) frameEnd(); }

// ---------------- creditos (opcion del titulo y tras la pantalla final) ----------------
static void creditsScreen(bool ending)
{
    if (ending) soundStop();
    titleGfx();
    if (ending) songPlay(&song_menu);
    logoKapShow();
    titleCenter(TX(T_C_ORIGINAL), 7, C_GREEN);
    titleCenter(TX(T_C_PROGRAM), 9, C_PURPLE);    titleCenter("JGNAVARRO", 10, C_RED1);
    titleCenter(TX(T_C_GFX), 11, C_PURPLE);        titleCenter("AZICUETANO", 12, C_RED1);
    titleCenter(TX(T_C_SOUND), 13, C_PURPLE);      titleCenter("MCKLAIN", 14, C_RED1);
    titleCenter(TX(T_C_TESTING), 15, C_PURPLE);    titleCenter("BLACKMORES JGONZA METR81 POMEZ666", 16, C_RED1);
    titleCenter(TX(T_C_MD), 18, C_GREEN);          titleCenter("KAPITOSTES 2026 V" GAME_VERSION, 19, C_RED2);
    if (ending) titleCenter(TX(T_C_THANKS), 24, C_RED2);
    fadeIn();
    waitRelease();
    while (!(JOY_readJoypad(JOY_1) & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START))) frameEnd();
    fxPlay(FX_MENU_ESC);
    waitRelease();
}

// ---------------- estadisticas (version MD): al acabar el juego (con el mejor tiempo) o al morir ----------------
static void timeStr(u32 steps, char* b)       // H:MM:SS (como mucho 9:59:59)
{
    u32 t = steps / 50; if (t > 35999) t = 35999;
    u16 h = t / 3600, m = (t / 60) % 60, sec = t % 60;
    b[0] = '0' + h; b[1] = ':'; b[2] = '0' + m / 10; b[3] = '0' + m % 10; b[4] = ':'; b[5] = '0' + sec / 10; b[6] = '0' + sec % 10; b[7] = 0;
}
static void fracStr(u16 a, u16 b, char* o)    // "a/b"
{
    char t[6]; intToStr(a, o, 1); strcat(o, "/"); intToStr(b, t, 1); strcat(o, t);
}
static void statLine(u16 label, const char* v, u8 row, u8 color)
{
    titleText(TX(label), 6, row, C_PURPLE);
    titleText(v, 34 - strlen(v), row, color);
}
void statsScreen(bool won)
{
    u8 itemsAll = 0, areas = 0, areasAll = 0;
    for (u8 n = 0; n < NUM_SCREENS; n++)
    {
        for (u8 i = 0; i < screens[n].nSt; i++) if (screens[n].st[i].kind <= 2) itemsAll++;
        if (mapPos[n][0] != 255) { areasAll++; if (mapSeen(n)) areas++; }
    }
    bool record = won && (bestTime == 0 || playSteps < bestTime);
    if (record) { bestTime = playSteps; bestSave(); }
    titleBlack();
    char b[12];
    titleCenter(TX(won ? T_S_TITLE : T_S_FAILED), 7, C_GREEN);
    timeStr(playSteps, b); statLine(T_S_TIME, b, 10, C_RED2);
    intToStr(kills, b, 1); statLine(T_S_KILLS, b, 12, C_RED1);
    fracStr(itemsGot, itemsAll, b); statLine(T_S_ITEMS, b, 14, C_RED1);
    fracStr(areas, areasAll, b); statLine(T_S_AREAS, b, 16, C_RED1);
    if (bestTime) { timeStr(bestTime, b); statLine(T_S_BEST, b, 19, C_RED2); }
    if (record) titleCenter(TX(T_S_RECORD), 21, C_GREEN);
    fadeIn();
#ifdef TEST_STATS
    for (;;) frameEnd();
#endif
    waitRelease();
    for (u16 f = 0; f < 1500 && !(JOY_readJoypad(JOY_1) & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START)); f++) frameEnd();    // un boton o 30 s
    waitRelease();
    fadeOut();
}

// ---------------- presentacion de personajes (como los finales de las recreativas), antes del rodillo de creditos ----------------
// Fondo negro; cada personaje en el centro con su animacion, su nombre debajo y ~3 s en pantalla (un boton pasa al siguiente).
// Los sprites van en PAL1 con la paleta compartida de sprites; el ojo del jefe es un decorado: se copia de la pantalla 41 con sus paletas.
typedef struct { const SpriteDefinition* def; u8 anim; u8 nf; u8 seq[8]; u8 speed; u16 name, sub; } CastMember;
static const CastMember CAST[] = {
    { &hero,       0, 4, { 0, 1, 2, 1 },             8, T_N_HERO,    T_N_HERO2 },
    { &babosa,     0, 2, { 0, 1 },                   12, T_N_SLUG,    0xFFFF },
    { &rana,       0, 4, { 0, 1, 0, 2 },             8, T_N_FROG,    0xFFFF },
    { &almeja,     0, 8, { 3, 2, 1, 0, 0, 0, 1, 2 }, 10, T_N_CLAM,    0xFFFF },
    { &planta,     0, 8, { 0, 1, 2, 3, 3, 2, 2, 1 }, 10, T_N_PLANT,   0xFFFF },
    { &disparador, 0, 4, { 0, 1, 2, 3 },             6, T_N_CANNON,  0xFFFF },
    { &torreta,    0, 3, { 0, 1, 2 },                10, T_N_TURRET,  0xFFFF },
    { &pulpo,      0, 6, { 0, 1, 2, 3, 4, 5 },       6, T_N_OCTOPUS, 0xFFFF },
};
#define CAST_N (sizeof(CAST) / sizeof(CAST[0]))
#define CAST_STEPS 150          // ~3 s por personaje
static bool castWait(void)      // un paso; TRUE si se ha pulsado un boton (pasar al siguiente)
{
    static u16 prev = 0xFFFF;
    frameEnd();
    u16 j = JOY_readJoypad(JOY_1), e = j & ~prev; prev = j;
    return (e & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START)) != 0;
}
void castShow(void)
{
    soundStop();
    titleBlack();                                   // fondo negro
    PAL_setPalette(PAL1, hero.palette->data, CPU);
    songPlay(&song_menu);
    titleCenter(TX(T_CAST), 4, C_GREEN);
    fadeIn();
    waitRelease();
    for (u8 i = 0; i < CAST_N; i++)
    {
        const CastMember* c = &CAST[i];
        bool big = (c->def == &hero);
        s16 x = big ? 160 - 12 : 160 - 8, y = big ? 88 : (c->def == &pulpo) ? 80 : 96;     // todos con los pies en la linea 112, sobre el nombre
        Sprite* sp = SPR_addSprite(c->def, x, y, TILE_ATTR(PAL1, TRUE, FALSE, FALSE));
        Sprite* ft = (c->def == &pulpo) ? SPR_addSprite(&pulpo_aba, x, y + 16, TILE_ATTR(PAL1, TRUE, FALSE, FALSE)) : NULL;
        if (sp) { SPR_setAutoAnimation(sp, FALSE); SPR_setAnim(sp, c->anim); SPR_setFrame(sp, c->seq[0]); }
        if (ft) SPR_setAutoAnimation(ft, FALSE);
        titleCenter(TX(c->name), 16, C_RED2);
        if (c->sub != 0xFFFF) titleCenter(TX(c->sub), 18, C_PURPLE);
        u8 k = 0, t = 0;
        for (u16 f = 0; f < CAST_STEPS; f++)
        {
            if (++t >= c->speed) { t = 0; k = (k + 1) % c->nf; if (sp) SPR_setFrame(sp, c->seq[k]); if (ft) SPR_setFrame(ft, k % 6); }
            SPR_update();
            if (castWait()) break;
        }
        if (sp) SPR_releaseSprite(sp);
        if (ft) SPR_releaseSprite(ft);
        SPR_update();
        titleRow(16); titleRow(18);
    }
    // el jefe: el ojo es un decorado de la pantalla 41 (StaticDef kind 9); se copia con sus tiles y paletas
    const ScreenDef* s41 = &screens[41];
    for (u8 k = 0; k < s41->nSt; k++)
    {
        const StaticDef* b = &s41->st[k];
        if (b->kind != 9) continue;
        frameEnd();
        PAL_setPalette(PAL0, s41->pal[0], CPU); PAL_setPalette(PAL1, s41->pal[1], CPU);
        VDP_loadTileData((const u32*) s41->tiles, BG_TILE_BASE, s41->ntiles, DMA);
        u8 c0 = 20 - b->w / 2, r0 = 15 - b->h;
        for (u8 r = 0; r < b->h; r++)
            for (u8 c = 0; c < b->w; c++)
            {
                u16 e = s41->map[(b->row + r) * 40 + b->col + c];
                VDP_setTileMapXY(BG_B, (e & 0xE000) | (BG_TILE_BASE + (e & 0x1FFF)), c0 + c, r0 + r);
            }
        titleCenter(TX(T_N_EYE), 16, C_RED2);
        for (u16 f = 0; f < CAST_STEPS; f++) if (castWait()) break;
        titleRow(16);
        VDP_clearPlane(BG_B, TRUE);
        break;
    }
    titleRow(4);
}

// ---------------- creditos finales: rodillo que sube sobre fondo negro (tras la pantalla final) ----------------
// El plano A tiene 32 filas y se ven 28: cada linea se escribe en su fila justo antes de entrar por abajo (la fila que reutiliza
// salio por arriba hace rato). Sube 1 px cada 2 pasos (25 px/s); con un boton pulsado va 8 veces mas rapido. Se para con
// "THANKS FOR PLAYING!" solo en el centro de la pantalla; a su izquierda el heroe corre sin moverse del sitio mientras sube el texto
// y se queda quieto cuando se para. Luego espera un boton.
typedef struct { u16 id; const char* s; u8 color; } RollLine;      // id = texto traducido (o 0xFFFF y s fijo); s = NULL e id 0xFFFF: linea en blanco
#define RL_T(id, c) { id, NULL, c }
#define RL_S(s, c)  { 0xFFFF, s, c }
#define RL_GAP      { 0xFFFF, NULL, 0 }
static const RollLine ROLL[] = {
    RL_S("OPERATION ALEXANDRA", C_RED2), RL_GAP, RL_GAP,
    RL_T(T_C_ORIGINAL, C_GREEN), RL_GAP,
    RL_T(T_C_PROGRAM, C_PURPLE), RL_S("JGNAVARRO", C_RED1), RL_GAP,
    RL_T(T_C_GFX, C_PURPLE), RL_S("AZICUETANO", C_RED1), RL_GAP,
    RL_T(T_C_SOUND, C_PURPLE), RL_S("MCKLAIN", C_RED1), RL_GAP,
    RL_T(T_C_TESTING, C_PURPLE), RL_S("BLACKMORES", C_RED1), RL_S("JGONZA", C_RED1), RL_S("METR81", C_RED1), RL_S("POMEZ666", C_RED1), RL_GAP,
    RL_T(T_C_PLAYER, C_PURPLE), RL_S("ARKOS TRACKER - TARGHAN", C_RED1), RL_GAP,         // terceros del original (solo en el rodillo final)
    RL_T(T_C_HOMAGE, C_PURPLE), RL_S("CHICAGO'S 30 - TOPO SOFT 1988", C_RED1), RL_GAP,
    RL_S("COPYRIGHT 2018 4MHZ", C_PURPLE), RL_GAP, RL_GAP, RL_GAP,
    RL_T(T_C_MD, C_GREEN), RL_S("KAPITOSTES 2026", C_RED2),
    RL_GAP, RL_GAP, RL_GAP, RL_GAP, RL_GAP, RL_GAP, RL_GAP, RL_GAP,       // 15 lineas en blanco: cuando el agradecimiento llega al centro,
    RL_GAP, RL_GAP, RL_GAP, RL_GAP, RL_GAP, RL_GAP, RL_GAP,               // todo lo anterior ya ha salido por arriba
    RL_T(T_C_THANKS, C_RED2),
};
#define ROLL_N (sizeof(ROLL) / sizeof(ROLL[0]))
void creditsRoll(void)              // va tras castShow: la musica del menu ya suena
{
    titleBlack();                                  // fondo negro (color de fondo = PAL0[0])
    const s16 stopAt = 224 + (ROLL_N - 1) * 8 - 108;   // la ultima linea queda en la linea 108 (centro)
    u16 written = 0;
    s16 sc = 0; u8 t = 0;
    VDP_setVerticalScroll(BG_A, 0);
    // el heroe, a la izquierda de donde se parara el agradecimiento (pies en la linea del texto: y 108..115)
    PAL_setPalette(PAL1, hero.palette->data, CPU);
    u8 tcol = (40 - strlen(TX(T_C_THANKS))) / 2;
    Sprite* hs = SPR_addSprite(&hero, tcol * 8 - 32, 116 - 24, TILE_ATTR(PAL1, TRUE, FALSE, FALSE));
    static const u8 WALK[4] = { 0, 1, 2, 1 };          // DSPR_PROTA_ANDAR
    u8 wa = 0, wt = 0;
    if (hs) { SPR_setAutoAnimation(hs, FALSE); SPR_setAnim(hs, 0); SPR_setFrame(hs, 0); }
    waitRelease();
    while (sc < stopAt)
    {
        if (hs && ++wt >= 8) { wt = 0; wa = (wa + 1) & 3; SPR_setFrame(hs, WALK[wa]); }       // corre en el sitio
        SPR_update();
        // escribir las lineas que estan a punto de entrar (contenido en y = 224 + i*8, fila del plano = (28 + i) & 31)
        while ((s16) written * 8 <= sc + 16)          // pasada la ultima linea se siguen limpiando filas (si no, reapareceria el principio)
        {
            u8 row = (28 + written) & 31;
            VDP_clearTileMapRect(BG_A, 0, row, 40, 1);
            if (written < ROLL_N)
            {
                const RollLine* l = &ROLL[written];
                const char* s = (l->id != 0xFFFF) ? TX(l->id) : l->s;
                if (s) titleCenter(s, row, l->color);
            }
            written++;
        }
        frameEnd();
        bool fast = (JOY_readJoypad(JOY_1) & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START)) != 0;
        if (fast) sc += 4; else if (++t >= 2) { t = 0; sc++; }
        if (sc > stopAt) sc = stopAt;
        VDP_setVerticalScroll(BG_A, sc);
    }
    if (hs) { SPR_setFrame(hs, 1); SPR_update(); }    // se para: de pie
    waitRelease();
    while (!(JOY_readJoypad(JOY_1) & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START))) frameEnd();
    fxPlay(FX_MENU_ESC);
    waitRelease();
    if (hs) { SPR_releaseSprite(hs); SPR_update(); }
    VDP_clearPlane(BG_A, TRUE);
    VDP_setVerticalScroll(BG_A, 0);
}

// ---------------- opciones ----------------
// Etiqueta en morado y valor en rojo (rojo2 el de la linea elegida), con el triangulo delante de la elegida. Izq/der cambia el valor,
// A/C/START entra en las acciones, B vuelve. Se guardan en la SRAM al salir.
enum { OP_LANG, OP_MUSIC, OP_SFX, OP_SOURCE, OP_DIFF, OP_BUTTONS, OP_UPJUMP, OP_MD, OP_TEST, OP_INTRO, OP_CLEAR, OP_BACK, OP_COUNT };
#define OPT_ROW0 9           // 12 lineas: filas 9..20
#define OPT_LCOL 6
#define OPT_VCOL 21
static const SongDef* const TEST_SONGS[3] = { &song_menu, &song_ingame, &song_intro };
static u8 testSel = 0;       // prueba de sonido: 0..2 canciones, 3.. efectos
static void optValue(u8 item, bool sel)
{
    char b[20]; const char* v = b; b[0] = 0;
    switch (item)
    {
        case OP_LANG: v = TX(T_O_LANGNAME); break;
        case OP_MUSIC: case OP_SFX: { u8 n = item == OP_MUSIC ? opt.music : opt.sfx; for (u8 k = 0; k < 7; k++) b[k] = k < n ? '[' : ']'; b[7] = 0; break; }
        case OP_SOURCE: v = (msuOn && opt.cd) ? "CD" : "FM"; break;          // sin MSU-MD solo hay FM
        case OP_DIFF: v = TX(opt.diff == 0 ? T_O_EASY : opt.diff == 1 ? T_O_NORMAL : T_O_HARD); break;
        case OP_BUTTONS: b[0] = opt.swap ? 'B' : 'A'; b[1] = ' '; b[2] = '/'; b[3] = ' '; b[4] = opt.swap ? 'A' : 'B'; b[5] = 0; break;
        case OP_UPJUMP: v = TX(opt.upjump ? T_O_ON : T_O_OFF); break;
        case OP_MD: v = TX(opt.md ? T_O_ON : T_O_OFF); break;
        case OP_TEST:
        {
            const char* w = TX(testSel < 3 ? T_O_SONG : T_O_FX); u8 n = 0;
            while (w[n] && n < 10) { b[n] = w[n]; n++; }
            b[n++] = ' ';
            u8 num = testSel < 3 ? testSel + 1 : testSel - 2;
            if (num >= 10) b[n++] = '0' + num / 10;
            b[n++] = '0' + num % 10; b[n] = 0;
            break;
        }
        default: break;
    }
    titleText(v, OPT_VCOL, OPT_ROW0 + item, sel ? C_RED2 : C_RED1);
}
static void optDraw(u8 sel)
{
    static const u16 LABEL[OP_COUNT] = { T_O_LANGUAGE, T_O_MUSIC, T_O_SFX, T_O_SOURCE, T_O_DIFFICULTY, T_O_BUTTONS, T_O_UPJUMP, T_O_MDMODE, T_O_SOUNDTEST, T_O_INTRO, T_O_CLEAR, T_O_BACK };
    for (u8 r = 6; r < 28; r++) titleRow(r);
    titleCenter(TX(T_O_TITLE), 7, C_GREEN);
    for (u8 i = 0; i < OP_COUNT; i++)
    {
        menuArrow(OPT_LCOL - 2, OPT_ROW0 + i, i == sel);
        titleText(TX(LABEL[i]), OPT_LCOL, OPT_ROW0 + i, (i >= OP_INTRO) ? (i == sel ? C_RED2 : C_RED1) : C_PURPLE);
        optValue(i, i == sel);
    }
}
static bool optConfirm(void)              // borrar record: ARE YOU SURE? NO / YES (empieza en NO)
{
    u8 yes = 0; u16 prev = 0xFFFF;
    u8 c = OPT_VCOL + strlen(TX(T_O_SURE)) + 1, row = OPT_ROW0 + OP_CLEAR;
    for (;;)
    {
        VDP_clearTileMapRect(BG_A, OPT_VCOL, row, 40 - OPT_VCOL, 1);
        titleText(TX(T_O_SURE), OPT_VCOL, row, C_RED1);
        titleText(TX(yes ? T_O_YES : T_O_NO), c, row, C_RED2);
        u16 e = 0;
        while (!e) { frameEnd(); u16 j = JOY_readJoypad(JOY_1); e = j & ~prev; prev = j; }
        if (e & (BUTTON_LEFT | BUTTON_RIGHT | BUTTON_UP | BUTTON_DOWN)) { yes ^= 1; fxPlay(FX_MENU_OPCION); continue; }
        if (e & BUTTON_B) yes = 0;
        if (e & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START)) { fxPlay(FX_MENU_ESC); return yes; }
    }
}
static void optionsScreen(void)
{
    u8 sel = 0; u16 prev = 0xFFFF;
    bool songChanged = FALSE, musicOn = TRUE;
    logo4mhzHide();
    optDraw(sel);
    fadeIn();
    for (;;)
    {
        frameEnd();
        u16 j = JOY_readJoypad(JOY_1), e = j & ~prev; prev = j;
        if (!e) continue;
        u8 old = sel;
        if (e & BUTTON_UP) sel = sel ? sel - 1 : OP_COUNT - 1;
        if (e & BUTTON_DOWN) sel = (sel + 1) % OP_COUNT;
        if (sel != old) { fxPlay(FX_MENU_OPCION); optDraw(sel); continue; }
        if (e & BUTTON_B) break;                       // B: volver
        s8 d = (e & BUTTON_RIGHT) ? 1 : (e & BUTTON_LEFT) ? -1 : 0;
        if (d)
        {
            switch (sel)
            {
                case OP_LANG: opt.lang = (opt.lang + NUM_LANGS + d) % NUM_LANGS; break;
                case OP_MUSIC: if ((d > 0 && opt.music < 7) || (d < 0 && opt.music > 0)) opt.music += d; break;
                case OP_SFX: if ((d > 0 && opt.sfx < 7) || (d < 0 && opt.sfx > 0)) opt.sfx += d; break;
                case OP_SOURCE:                         // se oye el cambio al momento: la musica del menu vuelve a empezar desde la nueva fuente
                    if (msuOn) { opt.cd ^= 1; soundSource(opt.cd); soundStop(); songPlay(&song_menu); songChanged = FALSE; musicOn = TRUE; } else d = 0;
                    break;
                case OP_DIFF: opt.diff = (opt.diff + 3 + d) % 3; break;
                case OP_BUTTONS: opt.swap ^= 1; break;
                case OP_UPJUMP: opt.upjump ^= 1; break;
                case OP_MD: opt.md ^= 1; break;
                case OP_TEST:
                    testSel = (testSel + 3 + NUM_FX + d) % (3 + NUM_FX);
                    if (testSel >= 3 && musicOn) { soundStop(); musicOn = FALSE; songChanged = TRUE; }     // en los efectos, sin musica (la del menu vuelve al salir)
                    break;
                default: d = 0; break;
            }
            if (d) { soundVolume(opt.music, opt.sfx); fxPlay(FX_MENU_OPCION); optDraw(sel); }
            continue;
        }
        if (!(e & (BUTTON_A | BUTTON_C | BUTTON_START))) continue;
        if (sel == OP_TEST)
        {
            if (testSel < 3) { songPlay(TEST_SONGS[testSel]); songChanged = TRUE; musicOn = TRUE; } else fxPlay(testSel - 3);
        }
        else if (sel == OP_INTRO)
        {
            fadeOut(); introPlay(); cpcEnd();
            titleGfx(); logo4mhzHide(); songPlay(&song_menu); songChanged = FALSE; musicOn = TRUE;
            optDraw(sel); fadeIn(); prev = 0xFFFF;
        }
        else if (sel == OP_CLEAR)
        {
            fxPlay(FX_MENU_ESC);
            if (optConfirm()) { hiScore = 0; hiSaved = 1; hiSave(); }
            optDraw(sel); prev = 0xFFFF;
        }
        else if (sel == OP_BACK) break;
    }
    fxPlay(FX_MENU_ESC);
    optSave();
    if (songChanged) { soundStop(); songPlay(&song_menu); }
    waitRelease();
}

// ---------------- pantalla de titulo (original: PANTALLA_MENU, Ppal.asm inicio_menu + Pinta_texto_Menu) ----------------
// Logo, BEST/LAST SCORE, menu START GAME / OPTIONS / CREDITS, version MD y copyright. Sin tocar el mando 30 s vuelve a ponerse la intro.
// Arriba arriba abajo abajo izq der izq der B A activa/desactiva el modo desarrollador (invulnerable con C, numero y salto de pantalla).
// ---------------- taller de timbres (easter egg del titulo; tambien -DTEST_PATCH para abrirlo directamente) ----------------
// Codigo en el titulo: izq izq der der arriba abajo arriba abajo B A. D-pad: mover el cursor. A sube y B baja el valor (con C pulsado, de 5 en 5; se
// repite al mantener). START toca la cancion o un efecto. Filas: SONG, PATCH (0-6: 0-2 efectos, 3-6 musica), FB y la tabla MUL DT TL AR D1R D2R SL RR
// por operador, VARIANT (0 = como al entrar, 1-3 = variantes calculadas: suave, redondo, coro) y tres acciones (A): SAVE AND EXIT (guarda en la SRAM),
// DEFAULT TIMBRES (vuelve a los de fabrica y borra lo guardado) y EXIT WITHOUT SAVING. Los operadores 2 y 4 son las portadoras: su TL lleva el volumen.
static FmPatch labOrig[7];
static u8 labSong = 1, labPat = 4, labVar = 0, labRow = 0, labCol = 0;
static const u8 LAB_MAX[8] = { 15, 7, 127, 31, 31, 31, 15, 15 };
static const char* const LAB_NAME[8] = { "MUL", "DT", "TL", "AR", "D1R", "D2R", "SL", "RR" };
static const u8 LAB_FX[3] = { FX_SALTO, FX_EXP_GRANDE, FX_COGER_OBJETO };
static u8 labGet(u8 prm, u8 o)
{
    const u8* q = fmPatches[labPat].op[o];
    switch (prm) { case 0: return q[0] & 15; case 1: return (q[0] >> 4) & 7; case 2: return q[1] & 127; case 3: return q[2] & 31;
                   case 4: return q[3] & 31; case 5: return q[4] & 31; case 6: return q[5] >> 4; default: return q[5] & 15; }
}
static void labPut(u8 prm, u8 o, u8 v)
{
    u8* q = fmPatches[labPat].op[o];
    switch (prm) { case 0: q[0] = (q[0] & 0xF0) | v; break; case 1: q[0] = (q[0] & 15) | (v << 4); break; case 2: q[1] = v; break;
                   case 3: q[2] = (q[2] & 0xE0) | v; break; case 4: q[3] = (q[3] & 0xE0) | v; break; case 5: q[4] = v; break;
                   case 6: q[5] = (q[5] & 15) | (v << 4); break; default: q[5] = (q[5] & 0xF0) | v; break; }
}
static void labStep(u8 maxv, u8* v, s8 d) { s16 n = *v + d; *v = n < 0 ? 0 : n > maxv ? maxv : n; }
static void labNum(u16 v, u8 col, u8 row, u8 color)
{
    char b[5]; u8 n = 0;
    if (v >= 100) b[n++] = '0' + v / 100;
    if (v >= 10) b[n++] = '0' + (v / 10) % 10;
    b[n++] = '0' + v % 10; b[n] = 0;
    VDP_clearTileMapRect(BG_A, col, row, 3, 1);
    titleText(b, col, row, color);
}
static void labVariant(u8 k)         // original + transformacion: moduladores = operadores 1 y 3; segunda portadora = operador 4
{
    FmPatch* p = &fmPatches[labPat]; *p = labOrig[labPat];
    u8 fb = (p->fbAlg >> 3) & 7;
    if (k == 1) { fb = fb > 2 ? fb - 2 : 0; p->op[0][1] += 8; p->op[2][1] += 8; p->op[3][1] += 10; }
    if (k == 2) { fb = fb / 2; p->op[0][1] += 16; p->op[2][1] += 16; p->op[3][1] += 16; }
    if (k == 3) { fb = fb > 1 ? fb - 1 : 0; p->op[0][1] += 4; p->op[2][1] += 4; p->op[3][0] = 0x30 | (p->op[1][0] & 15); }
    for (u8 o = 0; o < 4; o++) if (p->op[o][1] > 127) p->op[o][1] = 127;
    p->fbAlg = (fb << 3) | (p->fbAlg & 7);
}
#define LAB_ROWS 15           // 0 SONG, 1 PATCH, 2 FB, 3-10 tabla, 11 VARIANT, 12 SAVE AND EXIT, 13 DEFAULT TIMBRES, 14 EXIT WITHOUT SAVING
static const char* labMsg = NULL;
static u8 labY(u8 r) { return r < 3 ? 7 + r : 8 + r; }      // fila de pantalla de cada fila del taller (hay un hueco para la cabecera OP1..OP4)
static void labDraw(void)
{
    for (u8 r = 6; r < 28; r++) titleRow(r);
    titleCenter("TONE LAB", 6, C_GREEN);
    titleText("SONG", 4, 7, C_PURPLE);     labNum(labSong + 1, 14, 7, labRow == 0 ? C_RED2 : C_RED1);
    titleText("PATCH", 4, 8, C_PURPLE);    labNum(labPat, 14, 8, labRow == 1 ? C_RED2 : C_RED1);
    titleText("FB", 4, 9, C_PURPLE);       labNum((fmPatches[labPat].fbAlg >> 3) & 7, 14, 9, labRow == 2 ? C_RED2 : C_RED1);
    for (u8 o = 0; o < 4; o++) { char h[4] = { 'O', 'P', '1' + o, 0 }; titleText(h, 14 + o * 5, 10, C_GREEN); }
    for (u8 p = 0; p < 8; p++)
    {
        titleText(LAB_NAME[p], 4, 11 + p, C_PURPLE);
        for (u8 o = 0; o < 4; o++) labNum(labGet(p, o), 14 + o * 5, 11 + p, (labRow == 3 + p && labCol == o) ? C_RED2 : C_RED1);
    }
    titleText("VARIANT", 4, 19, C_PURPLE); labNum(labVar, 14, 19, labRow == 11 ? C_RED2 : C_RED1);
    titleText("SAVE AND EXIT", 4, 20, labRow == 12 ? C_RED2 : C_RED1);
    titleText("DEFAULT TONES", 4, 21, labRow == 13 ? C_RED2 : C_RED1);
    titleText("EXIT WITHOUT SAVING", 4, 22, labRow == 14 ? C_RED2 : C_RED1);
    menuArrow(2, labY(labRow), TRUE);
    if (labMsg) titleCenter(labMsg, 24, C_GREEN);
    titleCenter("A RAISE  B LOWER  C X5  START PLAY", 27, C_PURPLE);
}
static void labPlay(void)
{
    soundStop();
    if (labPat < 3) fxPlay(LAB_FX[labPat]); else songPlay(TEST_SONGS[labSong]);
}
static void labScreen(void)
{
    for (u8 i = 0; i < 7; i++) labOrig[i] = fmPatches[i];
    labMsg = NULL; labRow = 0;
    soundStop(); titleGfx(); songPlay(TEST_SONGS[labSong]);
    labDraw(); fadeIn();
    u16 prev = 0xFFFF, hold = 0;
    for (;;)
    {
        frameEnd();
        u16 j = JOY_readJoypad(JOY_1), e = j & ~prev; prev = j;
        s8 d = 0;
        if (j & (BUTTON_A | BUTTON_B)) { hold++; if ((e & (BUTTON_A | BUTTON_B)) || (hold > 20 && hold % 3 == 0)) d = (j & BUTTON_A) ? 1 : -1; } else hold = 0;
        if (!e && !d) continue;
        labMsg = NULL;
        if (e & BUTTON_UP) labRow = labRow ? labRow - 1 : LAB_ROWS - 1;
        if (e & BUTTON_DOWN) labRow = (labRow + 1) % LAB_ROWS;
        if (e & BUTTON_LEFT) labCol = labCol ? labCol - 1 : 3;
        if (e & BUTTON_RIGHT) labCol = (labCol + 1) % 4;
        if (e & BUTTON_START) labPlay();
        if (labRow >= 12)               // acciones: solo con A (sin repeticion)
        {
            if (!(e & BUTTON_A)) { labDraw(); continue; }
            if (labRow == 12) { patchesSave(); break; }
            if (labRow == 14) { patchesLoad(); break; }
            patchesDefault(); patchesErase();               // 13: timbres de fabrica y SRAM borrada
            for (u8 i = 0; i < 7; i++) labOrig[i] = fmPatches[i];
            labVar = 0; labMsg = "DEFAULT TONES RESTORED";
            fxPlay(FX_COGER_OBJETO); labDraw(); hold = 0; continue;
        }
        if (d)
        {
            if (j & BUTTON_C) d *= 5;
            if (labRow == 0) { labSong = (labSong + 3 + (d > 0 ? 1 : -1)) % 3; hold = 0; labPlay(); }
            else if (labRow == 1) { labPat = (labPat + 7 + (d > 0 ? 1 : -1)) % 7; labVar = 0; hold = 0; }
            else if (labRow == 2)
            {
                u8 fb = (fmPatches[labPat].fbAlg >> 3) & 7; labStep(7, &fb, d > 0 ? 1 : -1);
                fmPatches[labPat].fbAlg = (fb << 3) | (fmPatches[labPat].fbAlg & 7); patchTouch(labPat);
            }
            else if (labRow == 11) { labVar = (labVar + 4 + (d > 0 ? 1 : -1)) % 4; labVariant(labVar); patchTouch(labPat); hold = 0; }
            else { u8 v = labGet(labRow - 3, labCol); labStep(LAB_MAX[labRow - 3], &v, d); labPut(labRow - 3, labCol, v); patchTouch(labPat); }
        }
        labDraw();
    }
    soundStop();
    waitRelease();
}
static const u16 MENU_ITEMS[3] = { T_M_START, T_M_OPTIONS, T_M_CREDITS };
static u8 menuCol(void)
{
    u8 w = 0;
    for (u8 i = 0; i < 3; i++) if (strlen(TX(MENU_ITEMS[i])) > w) w = strlen(TX(MENU_ITEMS[i]));
    return (40 - w) / 2 + 1;
}
static void titleMenu(u8 sel)               // solo las 3 opciones: sin borrar nada, no parpadea (en espanol, con los textos mas largos, redibujar todo se salia del VBlank)
{
    u8 col = menuCol();
    for (u8 i = 0; i < 3; i++) menuItem(TX(MENU_ITEMS[i]), col, 11 + 2 * i, i == sel);
}
static void titleDraw(u8 sel)
{
    for (u8 r = 6; r < 28; r++) titleRow(r);
    titleText(TX(T_BEST), 22 - strlen(TX(T_BEST)), 7, C_GREEN);  titleNumber(hiScore, 23, 7, C_GREEN);
    titleText(TX(T_LAST), 22 - strlen(TX(T_LAST)), 8, C_RED1);   titleNumber(score, 23, 8, C_RED1);
    titleMenu(sel);
    titleCenter("MD VERSION KAPITOSTES 2026 V" GAME_VERSION, 19, C_RED2);
    titleText("COPYRIGHT 2018", 10, 21, C_PURPLE);
    if (devMode) titleCenter(TX(T_DEVMODE), 24, C_GREEN);
}
void titleScreen(void)
{
    static const u16 CODE[10] = { BUTTON_UP, BUTTON_UP, BUTTON_DOWN, BUTTON_DOWN, BUTTON_LEFT, BUTTON_RIGHT, BUTTON_LEFT, BUTTON_RIGHT, BUTTON_B, BUTTON_A };
    static const u16 CODE2[10] = { BUTTON_LEFT, BUTTON_LEFT, BUTTON_RIGHT, BUTTON_RIGHT, BUTTON_UP, BUTTON_DOWN, BUTTON_UP, BUTTON_DOWN, BUTTON_B, BUTTON_A };
    soundStop(); titleGfx(); songPlay(&song_menu);
    u8 sel = 0, code = 0, code2 = 0; u16 prev = 0xFFFF, idle = 0;
#ifdef TEST_PATCH
    labScreen();                // prueba: abre el taller de timbres nada mas llegar al titulo
    soundStop(); titleGfx(); songPlay(&song_menu);
#endif
#ifdef TEST_OPTIONS
    optionsScreen();            // prueba: abre las opciones nada mas llegar al titulo
#endif
#ifdef TEST_CREDITS
    creditsScreen(FALSE);
#endif
#ifdef TEST_ROLL
    castShow();
    creditsRoll();              // prueba: creditos finales
#endif
    titleDraw(sel);
    fadeIn();
#ifdef TEST_TITLEAUTO
    u16 af = 0;
#endif
    for (;;)
    {
        frameEnd();
        u16 j = JOY_readJoypad(JOY_1), e = j & ~prev; prev = j;
#ifdef TEST_TITLEAUTO
  #ifdef TEST_OPTAUTO
        if (++af == 100) e = BUTTON_DOWN; else if (af == 150) e = BUTTON_A;     // prueba: entra en OPCIONES
  #else
        if (++af == 150) e = BUTTON_A;           // prueba: elige START GAME a los ~3 s
  #endif
#endif
        if (j) idle = 0;
        else if (++idle >= 1500)                 // 30 s sin tocar nada: la intro (como la demo de los juegos de consola)
        {
            fadeOut(); introPlay(); cpcEnd();
            soundStop(); titleGfx(); songPlay(&song_menu); titleDraw(sel); fadeIn();
            idle = 0; prev = 0xFFFF; continue;
        }
        if (!e) continue;
        // codigo del taller de timbres (easter egg): igual que el otro, las flechas tambien mueven el menu y la B y la A del final no eligen
        if (e == CODE2[code2])
        {
            bool tail = code2 >= 8;
            if (++code2 == 10)
            {
                code = code2 = 0; fxPlay(FX_COGER_OBJETO); fadeOut(); labScreen(); fadeOut();
                titleGfx(); songPlay(&song_menu); titleDraw(sel); fadeIn(); prev = 0xFFFF; idle = 0; continue;
            }
            if (tail) continue;
        }
        else code2 = (e == CODE2[0]) ? 1 : 0;
        // codigo del modo desarrollador: las flechas tambien mueven el menu; la B y la A del final no eligen
        if (e == CODE[code])
        {
            bool tail = code >= 8;
            if (++code == 10) { devMode = !devMode; code = 0; fxPlay(FX_COGER_OBJETO); titleDraw(sel); continue; }
            if (tail) continue;
        }
        else code = (e == CODE[0]) ? 1 : 0;
        u8 old = sel;
        if (e & BUTTON_UP) sel = sel ? sel - 1 : 2;
        if (e & BUTTON_DOWN) sel = (sel + 1) % 3;
        if (sel != old) { fxPlay(FX_MENU_OPCION); titleMenu(sel); continue; }
        if (!(e & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START))) continue;
        if (sel == 0) break;
        fxPlay(FX_MENU_ESC);
        fadeOut();
        if (sel == 1) optionsScreen(); else creditsScreen(FALSE);
        fadeOut();
        titleGfx(); titleDraw(sel); fadeIn(); prev = 0xFFFF; idle = 0;
    }
    // START GAME: parpadeo rapido del original (~3 s) con FX_press_fire
    fxPlay(FX_PRESS_FIRE);
    for (u8 k = 0; k < 25; k++)
    {
        for (u8 f = 0; f < 6; f++) frameEnd();
        if (k & 1) menuItem(TX(T_M_START), menuCol(), 11, TRUE);
        else VDP_clearTileMapRect(BG_A, 0, 11, 40, 1);
    }
    fadeOut();
    VDP_clearPlane(BG_A, TRUE);
}

