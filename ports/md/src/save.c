// SRAM: puntuacion maxima, mejor tiempo y opciones (sacado de main.c). Los timbres FM se guardan en sound.c.
#include <genesis.h>
#include "resources.h"
#include "world_data.h"
#include "map_data.h"
#include "title_data.h"
#include "sound.h"
#include "game.h"
#include "play.h"
#include "lang_data.h"

// ---------------- puntuacion maxima en SRAM ----------------
// 12 bytes en la SRAM de la cartucho (cabecera con "RA"): marca "OPA1", puntuacion, y su complemento (si no cuadra, se ignora). Se guarda al acabar la partida y al pausar.
#define SRAM_MAGIC 0x4F504131UL
u32 hiSaved = 0;
void hiLoad(void)
{
    SRAM_enableRO();
    if (SRAM_readLong(0) == SRAM_MAGIC && SRAM_readLong(8) == ~SRAM_readLong(4) && SRAM_readLong(4) <= 9999UL) hiScore = SRAM_readLong(4);
    SRAM_disable();
    hiSaved = hiScore;
}
// mejor tiempo (version MD): 'TIM1', pasos de 50 Hz y su complemento, a partir del byte 24
#define TIME_MAGIC 0x54494D31UL
void bestLoad(void)
{
    SRAM_enableRO();
    if (SRAM_readLong(24) == TIME_MAGIC && SRAM_readLong(32) == ~SRAM_readLong(28)) bestTime = SRAM_readLong(28);
    SRAM_disable();
}
void bestSave(void)
{
    SRAM_enable();
    SRAM_writeLong(24, TIME_MAGIC); SRAM_writeLong(28, bestTime); SRAM_writeLong(32, ~bestTime);
    SRAM_disable();
}
// opciones: 'OPT2' + 7 bytes + suma, a partir del byte 12
#define OPT_MAGIC 0x4F505432UL
void optLoad(void)
{
    SRAM_enableRO();
    if (SRAM_readLong(12) == OPT_MAGIC)
    {
        u8 b[7], sum = 0;
        for (u8 k = 0; k < 7; k++) { b[k] = SRAM_readByte(16 + k); sum += b[k]; }
        if (sum == SRAM_readByte(23) && b[0] < NUM_LANGS && b[1] <= 7 && b[2] <= 7 && b[3] <= 2 && b[4] <= 1 && b[5] <= 1 && b[6] <= 1)
        { opt.lang = b[0]; opt.music = b[1]; opt.sfx = b[2]; opt.diff = b[3]; opt.swap = b[4]; opt.upjump = b[5]; opt.md = b[6]; }
    }
    // fuente de la musica (CD / FM): 'CM01' en el byte 224, valor y su complemento; sin dato, CD si hay MSU-MD
    opt.cd = 1;
    if (SRAM_readLong(224) == 0x434D3031UL && (u8) (SRAM_readByte(228) ^ SRAM_readByte(229)) == 0xFF && SRAM_readByte(228) <= 1) opt.cd = SRAM_readByte(228);
    SRAM_disable();
    soundSource(opt.cd);
    soundVolume(opt.music, opt.sfx);
}
void optSave(void)
{
    u8 b[7] = { opt.lang, opt.music, opt.sfx, opt.diff, opt.swap, opt.upjump, opt.md }, sum = 0;
    SRAM_enable();
    SRAM_writeLong(12, OPT_MAGIC);
    for (u8 k = 0; k < 7; k++) { SRAM_writeByte(16 + k, b[k]); sum += b[k]; }
    SRAM_writeByte(23, sum);
    SRAM_writeLong(224, 0x434D3031UL); SRAM_writeByte(228, opt.cd); SRAM_writeByte(229, (u8) ~opt.cd);
    SRAM_disable();
}
void hiSave(void)
{
    if (hiScore == hiSaved) return;
    SRAM_enable();
    SRAM_writeLong(0, SRAM_MAGIC); SRAM_writeLong(4, hiScore); SRAM_writeLong(8, ~hiScore);
    SRAM_disable();
    hiSaved = hiScore;
}

