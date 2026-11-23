// Jefe de la pantalla 41 y final del juego (sacado de main.c, H Boss.asm)
#include <genesis.h>
#include "resources.h"
#include "world_data.h"
#include "sound.h"
#include "game.h"
#include "play.h"

bool bossOn = FALSE, bossDying = FALSE;   // jefe (pantalla 41): torretas lanzadas / sin vida
static u8 bossHp = 30, bossFlashT = 0;

// ---------------- jefe de la pantalla 41 (H Boss.asm) ----------------
// El cuerpo del jefe es un decorado (stile 'boss'); su "sprite5" es solo la caja de impactos (30 vidas). Hasta leer TEXTO_5/6 no hay
// torretas ni jefe vulnerable. Al llegar a 0 vidas: explosiones aleatorias con temblor, TEXTO_7, pantalla final.
void bossStart(void)                // activa_enemigos_boss: las 4 torretas aparecen una a una (40 frames y explosion entre cada una)
{
    bossOn = TRUE;
    for (u8 i = 0; i < cur->nEn && i < MAX_ENEMIES; i++)
    {
        spawnEnemy(i); fxPlay(FX_EXP_GRANDE);
        for (u8 f = 0; f < 40; f++) { SPR_update(); frameEnd(); }
    }
}

static void bossShake(u16 f) { bgScroll((f & 1) ? 4 : 0); }

static void endText(const char* s, u8 col, u8 row)          // Imprime_Texto del final (fuente roja)
{
    for (u8 i = 0; s[i]; i++) if (s[i] != ' ') hudPut(hud_font[s[i] - 32], col + i, row);
}

void endScreen(void)                // pantalla 50 + textos finales, sin HUD; con una tecla reinicia
{
    SPR_setVisibility(gHeroSpr, HIDDEN); SPR_setVisibility(gPortrait, HIDDEN);
    loadScreen(50);
    VDP_clearPlane(BG_A, TRUE);        // fuera el HUD (el logo queda libre)
    static const u8 ROWS[5] = { 13, 14, 15, 17, 20 };
    for (u8 k = 0; k < 5; k++) endText(TX(T_END + k), (40 - strlen(TX(T_END + k))) / 2, ROWS[k]);      // centrados, como en el original
    for (u8 g = 0; g < 9; g++) hudPut(hud_gameover[g], 16 + g, 23);
    SPR_update();
    waitFrames(30);
#ifdef TEST_NOWAIT
    for (;;) frameEnd();
#endif
    while (JOY_readJoypad(JOY_1) & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START)) frameEnd();
    while (!(JOY_readJoypad(JOY_1) & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START))) frameEnd();
    fadeOut();
    statsScreen(TRUE);                     // version MD: informe de la mision
    castShow();                            // presentacion de personajes
    creditsRoll();                         // creditos finales (rodillo)
    fadeOut();
    gameOver = TRUE;
}

static void bossEnding(Sprite* heroSpr, u8 hp)    // ending (H Boss.asm)
{
    timing = FALSE;
    s16 tx[4], ty[4];
    for (u8 k = 0; k < 4; k++) { tx[k] = k < cur->nEn ? cur->en[k].x : 40 + k * 60; ty[k] = k < cur->nEn ? cur->en[k].y : 100; }
    clearActors();                                                   // las torretas pasan a ser explosiones
    static const s16 XR[4][2] = { { 0, 64 }, { 80, 144 }, { 160, 224 }, { 240, 304 } };       // rangos (bytes*4) de nueva_posicion_ee
    Sprite* ex[4]; s16 ex_t[4];
    for (u8 k = 0; k < 4; k++)
    {
        ex[k] = SPR_addSprite(&explo2, tx[k], ty[k], TILE_ATTR(sprPal, TRUE, FALSE, FALSE)); SPR_setAutoAnimation(ex[k], FALSE);
        SPR_setVisibility(ex[k], HIDDEN);
        ex_t[k] = -(s16)((k + 1) * 8);                               // retraso inicial ID*4 pasos
    }
    for (u8 phase = 0; phase < 2; phase++)
    {
        if (phase == 1)
        {
            for (u8 k = 0; k < 4; k++) SPR_setVisibility(ex[k], HIDDEN);
            bgScroll(0); SPR_update(); waitFrames(2);
            showText(TEXTO(7));                                       // espera una tecla
            for (u8 k = 0; k < 4; k++) { SPR_setFrame(ex[k], 5); SPR_setVisibility(ex[k], VISIBLE); }
        }
        for (u16 f = 0; f < 250; f++)                                // 250 pasos de 50 Hz (original)
        {
            bossShake(f);
            if (phase == 0)
                for (u8 k = 0; k < 4; k++)
                {
                    ex_t[k]++;
                    if (ex_t[k] < 0) continue;
                    if (ex_t[k] == 0) { SPR_setVisibility(ex[k], VISIBLE); fxPlay(FX_EXP_GRANDE); }
                    u8 step = ex_t[k] / 4;
                    if (step >= 7)                                   // nueva_posicion_ee
                    {
                        SPR_setPosition(ex[k], XR[k][0] + random() % (XR[k][1] - XR[k][0]), 48 + random() % 144);
                        ex_t[k] = 0; step = 0; fxPlay(FX_EXP_GRANDE);
                    }
                    SPR_setFrame(ex[k], EXSEQ[step]);
                }
            SPR_update(); frameEnd();
        }
    }
    bgScroll(0);
    // puntos: vida restante + PUNTOS_BOSS (50)
    score += 50 + hp; if (score > hiScore) hiScore = score;
    endScreen();
}

// bala del heroe en (px, py) contra el ojo del jefe: cuadro centrado en el ojo (x 160); subido y recortado por abajo, la base queda
// justo bajo el punto amarillo. TRUE si la bala se gasta en el jefe
bool bossShot(s16 px, s16 py)
{
    if (!bossOn || bossDying || curN != 41 || px < 152 || px > 168 || py < 105 || py > 120) return FALSE;
    if (--bossHp == 0) bossDying = TRUE; else { bossFlashPal(TRUE); bossFlashT = 4; fxPlay(FX_IMP_ART_CERRADO); }      // EFECTO_FLASH + FX_imp_art_cerrado
    return TRUE;
}

void bossUpdate(Sprite* heroSpr, u8 hp)    // cada fotograma: fin del destello y, sin vida, el final
{
#ifdef TEST_BOSSHIT
    { static u16 tf = 0; if (++tf % 90 == 0) { bossFlashPal(TRUE); bossFlashT = 4; } }       // prueba del destello del jefe
#endif
    if (bossFlashT && --bossFlashT == 0) bossFlashPal(FALSE);
    if (bossDying) bossEnding(heroSpr, hp);
}

void bossReset(void) { bossOn = FALSE; bossDying = FALSE; bossHp = 30; bossFlashT = 0; }
