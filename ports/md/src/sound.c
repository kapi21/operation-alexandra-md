#include <genesis.h>
#include "sound_data.h"
#include "sound.h"

// ---------------- sonido: musica y efectos del original en FM (YM2612) + ruido en el PSG ----------------
// El reproductor Arkos del original se ejecuta en Python (tools/arkos.py) y tools/export_md_sound.py convierte sus registros del AY en flujos
// prerenderizados a 50 Hz. Aqui la HInt (cada 48 lineas, justo bajo el HUD) los reproduce a 50 Hz reales en PAL y en NTSC con un acumulador.
// Musica: canales FM 1-3; efectos: canales FM 4-5 (no cortan la musica); el ruido de ambos va al canal 3 del PSG.
static const SongDef* sSong = NULL;
static volatile u8 vMusic = 7, vFx = 7;          // volumen 0..7 (opciones): cada paso baja ~3 dB, 0 = sin sonido
static u8 attNoise(u8 nz, u8 v)                  // ruido PSG con el volumen aplicado (atenuacion 15 = callado)
{
    if ((nz >> 4) == 15) return nz;
    if (v == 0) return 0xF0;
    u8 a = (nz >> 4) + (7 - v) * 2;
    return (a > 15 ? 15 : a) << 4 | (nz & 15);
}
static const u8* volatile sClick = NULL;      // intro: datos del canal 1 para este fotograma de la pelicula (3 bytes)
static u16 sPos = 0;
static const SongDef* sSongReq = NULL;          // cancion pedida: la carga soundTick (el YM solo se toca desde la HInt)
static volatile bool sSongStop = FALSE, sFxStop = FALSE;
static bool mKeyed[3] = { FALSE, FALSE, FALSE };
static u16 mFr[3] = { 0xFFFF, 0xFFFF, 0xFFFF };
static u8 mTl[3] = { 0xFF, 0xFF, 0xFF };

// Efectos en FM (YM2612): canales 4 y 5 del chip (0 y 1 aqui), asi no cortan a la musica. Cada efecto lleva su frecuencia y nivel por
// fotograma (4 bytes: freq u16 = bloque<<11 | F-number, TL, ruido PSG). Todas las escrituras al YM se hacen en soundTick (HInt): fxPlay solo encola.
static const FmPatch fmDefault[7] = {      // timbres de fabrica; los que suenan estan en fmPatches (RAM) y se pueden cambiar desde el taller de timbres
    // Timbres afinados de oido en consola con el taller de timbres (23-nov). Valores originales anteriores: docs/timbres_fm.md
    // 0 "lead": algoritmo 4 (dos pares modulador->portadora), portadoras a 1x y 2x (suave: menos feedback, moduladores y octava mas bajos)
    { (1 << 3) | 4, { { 0x01, 42, 31, 0, 0, 0x0F }, { 0x01, 0, 31, 0, 0, 0x0F }, { 0x02, 48, 31, 0, 0, 0x0F }, { 0x02, 20, 31, 0, 0, 0x0F } } },
    // 1 grave metalico (explosiones, aterrizaje, puerta): redondo (casi senoidal)
    { (3 << 3) | 4, { { 0x01, 34, 31, 0, 0, 0x0F }, { 0x01, 0, 31, 0, 0, 0x0F }, { 0x03, 38, 31, 0, 0, 0x0F }, { 0x01, 22, 31, 0, 0, 0x0F } } },
    // 2 campana (coger/usar objeto): moduladores inarmonicos, segunda portadora desafinada (coro)
    { (0 << 3) | 4, { { 0x07, 42, 31, 0, 0, 0x0F }, { 0x01, 0, 31, 0, 0, 0x0F }, { 0x05, 48, 31, 0, 0, 0x0F }, { 0x31, 8, 31, 0, 0, 0x0F } } },
    // 3 bajo (menu e intro): la modulacion decae tras cada nota (pulso con cuerpo); suave
    { (3 << 3) | 4, { { 0x01, 34, 31, 10, 0, 0x58 }, { 0x01, 0, 31, 0, 0, 0x0F }, { 0x01, 38, 31, 8, 0, 0x58 }, { 0x01, 18, 31, 0, 0, 0x0F } } },
    // 4 lead (musica): brillante, portadoras a 1x y 2x con modulacion que decae
    { (4 << 3) | 4, { { 0x01, 30, 31, 6, 0, 0x48 }, { 0x01, 0, 31, 0, 0, 0x0F }, { 0x02, 36, 31, 6, 0, 0x48 }, { 0x02, 12, 31, 0, 0, 0x0F } } },
    // 5 pad/arpegio (musica): casi sinusoidal, con un par desafinado para dar cuerpo
    { (2 << 3) | 4, { { 0x01, 46, 31, 0, 0, 0x0F }, { 0x01, 0, 31, 0, 0, 0x0F }, { 0x31, 50, 31, 0, 0, 0x0F }, { 0x31, 6, 31, 0, 0, 0x0F } } },
    // 6 bajo de la musica del juego: como el 3 pero con la segunda portadora desafinada (coro)
    { (4 << 3) | 4, { { 0x01, 30, 31, 10, 0, 0x58 }, { 0x01, 0, 31, 0, 0, 0x0F }, { 0x01, 34, 31, 8, 0, 0x58 }, { 0x31, 8, 31, 0, 0, 0x0F } } },
};
FmPatch fmPatches[7];
static volatile u8 vPatchDirty = 0;
void patchTouch(u8 pat) { vPatchDirty |= 1 << pat; }
void patchesDefault(void) { memcpy(fmPatches, fmDefault, sizeof(fmPatches)); vPatchDirty = 0x7F; }
// SRAM: 'TIMB' en el byte 40, suma de los datos (long) en el 44 y los 7 parches desde el 48 (175 bytes); si no cuadra se usan los de fabrica
#define PATCH_MAGIC 0x54494D42UL
#define PATCH_OFS 40
static u32 patchSum(const u8* b) { u32 s = 0; for (u16 i = 0; i < sizeof(fmPatches); i++) s += b[i] * (u32)(i + 1); return s; }
void patchesLoad(void)
{
    patchesDefault();
    SRAM_enableRO();
    if (SRAM_readLong(PATCH_OFS) == PATCH_MAGIC)
    {
        u8 b[sizeof(fmPatches)];
        for (u16 i = 0; i < sizeof(b); i++) b[i] = SRAM_readByte(PATCH_OFS + 8 + i);
        if (patchSum(b) == SRAM_readLong(PATCH_OFS + 4)) memcpy(fmPatches, b, sizeof(b));
    }
    SRAM_disable();
}
void patchesSave(void)
{
    const u8* b = (const u8*) fmPatches;
    SRAM_enable();
    for (u16 i = 0; i < sizeof(fmPatches); i++) SRAM_writeByte(PATCH_OFS + 8 + i, b[i]);
    SRAM_writeLong(PATCH_OFS + 4, patchSum(b));
    SRAM_writeLong(PATCH_OFS, PATCH_MAGIC);
    SRAM_disable();
}
void patchesErase(void) { SRAM_enable(); SRAM_writeLong(PATCH_OFS, 0); SRAM_disable(); }
// el parche FM de cada efecto (fxPatch) lo genera tools/export_md_sound.py en sound_data.c
static const FxDef* fmFx[2] = { NULL, NULL };
static u16 fmPos[2] = { 0, 0 };
static bool fmKeyOn[2] = { FALSE, FALSE };
static u8 fmPat[2] = { 0, 0 };
static volatile u8 fmQ[4];
static volatile u8 fmQh = 0, fmQt = 0;

void fxPlay(u8 id) { u8 h = fmQh; if (((h + 1) & 3) != fmQt) { fmQ[h] = id; fmQh = (h + 1) & 3; } }
void songPlay(const SongDef* sg) { sSongStop = FALSE; sSongReq = sg; }

// OJO: el 68000 solo puede escribir en el YM2612 (zona del Z80) si tiene el bus del Z80; YM2612_writeReg no lo pide (en emuladores funciona sin pedirlo, en consola no)
static void fmInit(void)
{
    u16 bus = Z80_getAndRequestBus(TRUE);
    YM2612_writeReg(0, 0x22, 0);        // LFO fuera
    YM2612_writeReg(0, 0x27, 0);        // canal 3 en modo normal
    YM2612_writeReg(0, 0x2B, 0);        // sin DAC
    YM2612_writeReg(0, 0x28, 0x04); YM2612_writeReg(0, 0x28, 0x05);
    if (!bus) Z80_releaseBus();
}
static void fmLoadP(u8 part, u8 c, u8 pat)
{
    static const u8 OFF[4] = { 0, 8, 4, 12 };        // operadores 1,2,3,4 en el orden de registros del YM2612
    const FmPatch* p = &fmPatches[pat];
    for (u8 o = 0; o < 4; o++)
    {
        u8 r = OFF[o] + c;
        YM2612_writeReg(part, 0x30 + r, p->op[o][0]); YM2612_writeReg(part, 0x40 + r, p->op[o][1]);
        YM2612_writeReg(part, 0x50 + r, p->op[o][2]); YM2612_writeReg(part, 0x60 + r, p->op[o][3]);
        YM2612_writeReg(part, 0x70 + r, p->op[o][4]); YM2612_writeReg(part, 0x80 + r, p->op[o][5]);
        YM2612_writeReg(part, 0x90 + r, 0);
    }
    YM2612_writeReg(part, 0xB0 + c, p->fbAlg);
    YM2612_writeReg(part, 0xB4 + c, 0xC0);              // salida izquierda y derecha
}
static void fmLoad(u8 c, u8 pat) { fmLoadP(1, c, pat); }          // efectos: canales FM 4 y 5
static void soundTick(void)          // un paso de 50 Hz (lo llama la HInt con un acumulador: 4,8 HInt por paso en NTSC, 4 en PAL)
{
    u16 bus = Z80_getAndRequestBus(TRUE);
    if (sFxStop) { sFxStop = FALSE; for (u8 c = 0; c < 2; c++) { if (fmFx[c]) YM2612_writeReg(0, 0x28, 0x04 + c); fmFx[c] = NULL; } }
    // --- efectos nuevos ---
    while (fmQt != fmQh)
    {
        u8 id = fmQ[fmQt]; fmQt = (fmQt + 1) & 3;
        u8 c = !fmFx[0] ? 0 : !fmFx[1] ? 1 : (fmPos[0] >= fmPos[1] ? 0 : 1);        // canal libre o el que lleva mas tiempo sonando
        YM2612_writeReg(0, 0x28, 0x04 + c);
        fmLoad(c, fxPatch[id]);
        fmFx[c] = &fxs[id]; fmPos[c] = 0; fmPat[c] = fxPatch[id];
        fmKeyOn[c] = FALSE;
    }
    // --- musica (FM canales 1-3 + ruido PSG) ---
    if (sSongStop) { sSongStop = FALSE; sSong = NULL; for (u8 c = 0; c < 3; c++) { YM2612_writeReg(0, 0x28, c); mKeyed[c] = FALSE; } }
    if (sSongReq)
    {
        sSong = sSongReq; sSongReq = NULL; sPos = 0;
        for (u8 c = 0; c < 3; c++) { YM2612_writeReg(0, 0x28, c); fmLoadP(0, c, sSong->patch[c]); mKeyed[c] = FALSE; mFr[c] = 0xFFFF; mTl[c] = 0xFF; }
    }
    if (vPatchDirty)         // taller de timbres: parche cambiado, se recarga en los canales de musica que lo usan
    {
        u8 d = vPatchDirty; vPatchDirty = 0;
        if (sSong) for (u8 c = 0; c < 3; c++) if (d & (1 << sSong->patch[c])) { fmLoadP(0, c, sSong->patch[c]); mTl[c] = 0xFF; }
    }
    const u8* m = NULL;
    if (sSong) { m = sSong->data + (u32)sPos * 10; if (++sPos >= sSong->frames) sPos = sSong->loopTo; }
    u8 nz = 0xF0;
    if (m)
        for (u8 c = 0; c < 3; c++)
        {
            const u8* f = (c == 0 && sClick) ? sClick : m + c * 3;         // intro: el canal 1 lo marcan los chasquidos del dialogo
            u16 fr = f[0] | (f[1] << 8); u8 tl = f[2] & 0x7F; bool retrig = (f[2] & 0x80) != 0;
            if (tl != 127) tl = (vMusic == 0) ? 127 : (tl + (7 - vMusic) * 4 > 126 ? 126 : tl + (7 - vMusic) * 4);    // volumen de la musica (opciones)
            const FmPatch* p = &fmPatches[sSong->patch[c]];
            if (tl == 127)
            {
                if (mKeyed[c]) { YM2612_writeReg(0, 0x28, c); mKeyed[c] = FALSE; }
                continue;
            }
            if (fr != mFr[c]) { YM2612_writeReg(0, 0xA4 + c, fr >> 8); YM2612_writeReg(0, 0xA0 + c, fr & 255); mFr[c] = fr; }
            if (tl != mTl[c])
            {
                u16 t2 = p->op[1][1] + tl, t4 = p->op[3][1] + tl;
                YM2612_writeReg(0, 0x40 + 8 + c, t2 > 127 ? 127 : t2); YM2612_writeReg(0, 0x40 + 12 + c, t4 > 127 ? 127 : t4); mTl[c] = tl;
            }
            if (!mKeyed[c] || retrig)
            {
                if (mKeyed[c]) YM2612_writeReg(0, 0x28, c);
                YM2612_writeReg(0, 0x28, 0xF0 | c); mKeyed[c] = TRUE;
            }
        }
    if (m) nz = attNoise(m[9], vMusic);
    // --- efectos (FM + ruido PSG) ---
    for (u8 c = 0; c < 2; c++)
    {
        if (!fmFx[c]) continue;
        const u8* f = fmFx[c]->data + (u32)fmPos[c] * 4;
        u16 fr = f[0] | (f[1] << 8); u8 tl = f[2];
        if (tl != 127) tl = (vFx == 0) ? 127 : (tl + (7 - vFx) * 4 > 126 ? 126 : tl + (7 - vFx) * 4);           // volumen de los efectos (opciones)
        const FmPatch* p = &fmPatches[fmPat[c]];
        YM2612_writeReg(1, 0xA4 + c, fr >> 8); YM2612_writeReg(1, 0xA0 + c, fr & 255);
        u16 t2 = p->op[1][1] + tl, t4 = p->op[3][1] + tl;
        YM2612_writeReg(1, 0x40 + 8 + c, t2 > 127 ? 127 : t2); YM2612_writeReg(1, 0x40 + 12 + c, t4 > 127 ? 127 : t4);
        if (!fmKeyOn[c]) { YM2612_writeReg(0, 0x28, 0xF4 + c); fmKeyOn[c] = TRUE; }
        if ((f[3] >> 4) != 0xF && vFx) nz = attNoise(f[3], vFx);
        if (++fmPos[c] >= fmFx[c]->frames) { YM2612_writeReg(0, 0x28, 0x04 + c); fmFx[c] = NULL; }
    }
    if (!bus) Z80_releaseBus();
    PSG_setNoise((nz & 4) ? PSG_NOISE_TYPE_WHITE : PSG_NOISE_TYPE_PERIODIC, nz & 3); PSG_setEnvelope(3, nz >> 4);
}
void soundStop(void)          // solo marca: el YM lo toca unicamente soundTick (HInt), para no mezclar accesos
{
    sSongReq = NULL; sSongStop = TRUE; sFxStop = TRUE; sClick = NULL;
    fmQh = fmQt = 0;
    PSG_reset();
}

#define HINT_LINES 48
static volatile u16 sHintAcc = 0;
static u16 sHintRate = 240;      // HInt por segundo: 4 por fotograma (224 / 48) x 60 (NTSC) o 50 (PAL)

HINTERRUPT_CALLBACK hintCb(void)
{
    sHintAcc += 50;                                   // el sonido avanza a 50 Hz: una de cada 4,8 (4 en PAL) HInt
    if (sHintAcc >= sHintRate) { sHintAcc -= sHintRate; soundTick(); }
}

void soundInit(void)
{
    PSG_reset();
    patchesDefault();
    fmInit();
    sHintRate = IS_PAL_SYSTEM ? 200 : 240;
    VDP_setHIntCounter(HINT_LINES - 1);
    SYS_setHIntCallback(hintCb);
    VDP_setHInterrupt(TRUE);
}

void soundClick(const u8* f3) { sClick = f3; }
void soundVolume(u8 music, u8 fx) { vMusic = music > 7 ? 7 : music; vFx = fx > 7 ? 7 : fx; }
