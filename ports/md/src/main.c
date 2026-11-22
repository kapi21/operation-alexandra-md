#include <genesis.h>
#include "resources.h"
#include "hud_data.h"
#include "world_data.h"
#include "light_data.h"
#include "title_data.h"
#include "sound_data.h"
#include "intro_data.h"

// Hitbox del heroe dentro del sprite de 24x24 (margen lateral como el original)
#define HB_L      4
#define HB_R      19      // ultimo pixel ocupado
#define HB_H      24
#define WALK_SPEED 2      // px por frame

// Trayectorias del original (H Bloques1KB.asm): px por paso, un paso cada 2 frames
static const u8 JUMP_UP[]   = { 8, 8, 6, 6, 4, 4, 2, 2, 0, 0, 0 };   // 3 pasos de pausa arriba: PATH_SALTO_VERTICAL sigue con 3 ceros
static const u8 FALL_DOWN[] = { 2, 4, 4, 6, 6, 8 };   // luego 8 (GRAVEDAD)
#define JUMP_LEN  sizeof(JUMP_UP)
#define FALL_LEN  sizeof(FALL_DOWN)

static u8 shakeT = 0;               // temblor de pantalla de las explosiones grandes de enemigos (fotogramas restantes)
static u16 sprPal = PAL2;          // paleta de los sprites del juego (PAL1 en las pantallas con efecto de luz, PAL2 en el resto)
static Sprite* gHeroSpr = NULL;
static const ScreenDef* cur;     // pantalla actual
static u8 curN;
static bool bossOn = FALSE, bossDying = FALSE;   // jefe (pantalla 41): torretas lanzadas / sin vida
static u8 bossHp = 30, bossFlashT = 0;
static u32 taken = 0;            // bit = ID del objeto (TABLA_OBJETOS del original, pero 1 = ya cogido/usado/abierto)
static u32 suppressed = 0;       // IDs desactivados hasta recargar la pantalla (texto sin desactivar del original)
#define PLAY_TOP     48          // orig y=40 (+8): inicio de la zona de juego bajo la HUD
#define PLAY_BOTTOM  208         // orig y=200 (+8)

static bool solidAt(s16 px, s16 py)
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

static bool feetAt(s16 px, s16 py);      // pies de un pulpo muerto: objeto sobre el que se puede subir (definida mas abajo)

// Hay obstaculo en la columna px entre y0..y1 (incl.)
static bool solidCol(s16 px, s16 y0, s16 y1)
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

// ---------------- disparos y enemigos ----------------
#define MAX_BULLETS   5        // DISPARO0..4 del original
#define BULLET_SPEED  6        // px por frame (original: 3 bytes/paso)
#define BULLET_VSPEED 5        // px por frame en vertical (original: 10 px/paso)
#define SHOT_SHORT    18       // frames de vuelo del disparo corto horizontal (ajustado a ojo contra el original: un paso menos)
#define SHOT_SHORT_DIAG 14     // en oblicuo (original LONG_DISPARO_OB=7)
#define SHOT_SHORT_VERT 17     // vertical: la diagonal + 3 frames (~2 ladrillos de 8 px a 5 px/frame)
#define FIRE_INTERVAL 24       // INTERVALO_DISPARO=12 pasos del original x 2 frames por paso
#define MAX_ENEMIES   6
#define MAX_EBULLETS  3        // DISPARO2..4 del original (disparos enemigos)
#define ENEMY_HP      3
#define EBULLET_SPEED 2        // px por frame (el original dispara en linea recta hacia el heroe; ajustable)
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
#define FLASH_FRAMES  4      // destello blanco al recibir un disparo

typedef struct { u8 st; s16 x, y, vx, vy; u8 t; Sprite* spr; } Bullet;   // st: 0 libre, 1 vuela, 2 explota
typedef struct { bool alive; s16 x, y, min, max; s8 dir; u8 hp, t, exT; Sprite* spr; Sprite* ex; Sprite* ft;
                 u8 type, w, h, ph, step, cad, fl, frm, tm, ji; bool vert; u16 cd, acc; } Enemy;
typedef struct { bool on; u8 kind, pi; s8 sgn; s16 x, y; s32 fx, fy, vx, vy; Sprite* spr; } EBullet;   // kind 0 recta, 1 parabola (plantas)

static Bullet bullets[MAX_BULLETS];
static Enemy  enemies[MAX_ENEMIES];
static EBullet ebullets[MAX_EBULLETS];

static bool feetAt(s16 px, s16 py)
{
    for (u8 k = 0; k < MAX_ENEMIES; k++)
    {
        const Enemy* e = &enemies[k];
        if (!e->alive && e->ft && px >= e->x && px < e->x + 16 && py >= e->y + 16 && py < e->y + 32) return TRUE;
    }
    return FALSE;
}

static void enFrame(Enemy* e, u8 f) { e->frm = f; SPR_setFrame(e->spr, f); }
static const SpriteDefinition* enDef(u8 type, bool white)
{
    if (type == EN_BABOSA)     return white ? &babosa_w : &babosa;
    if (type == EN_DISPARADOR) return white ? &disparador_w : &disparador;
    if (type == EN_PLANTA)     return white ? &planta_w : &planta;
    if (type == EN_PULPO)      return white ? &pulpo_w : &pulpo;
    if (type == EN_BOMBONA)    return white ? &bombona_w : &bombona;
    if (type == EN_TORRETA)    return white ? &torreta_w : &torreta;
    if (type == EN_RANAS)      return &rana;
    return white ? &almeja_w : &almeja;
}
static void enFlash(Enemy* e, bool on)
{
    SPR_setDefinition(e->spr, enDef(e->type, on));
    SPR_setFrame(e->spr, e->frm);
    e->fl = on ? FLASH_FRAMES : 0;
}

static bool hitEnemy(Enemy* e, s16 px, s16 py)
{
    return e->alive && px >= e->x - 2 && px <= e->x + e->w + 1 && py >= e->y - 2 && py <= e->y + e->h + 1;
}

static void fxPlay(u8 id);
static void killEnemy(Enemy* e)
{
    e->alive = FALSE;
    SPR_releaseSprite(e->spr); e->spr = NULL;
    if (e->ft) SPR_setFrame(e->ft, 3);                              // pulpo: los pies se quedan donde muere la cabeza (frame 3 del original)
    // original: DSPR_EXPLOSION_MALO (16x16: almeja, planta, torreta, pulpo, bombona) o _MALO8 (16x8: babosa, rana, disparador), en la posicion del enemigo
    bool big = (e->type == EN_ALMEJA || e->type == EN_ALMEJA_D || e->type == EN_PLANTA || e->type == EN_TORRETA || e->type == EN_PULPO || e->type == EN_BOMBONA);
    if (big) shakeT = 12;
    fxPlay(big ? 4 : 3);                                              // FX_exp_grande / FX_exp_pequena
    e->ex = SPR_addSprite(big ? &explo2 : &explo, e->x, e->y, TILE_ATTR(sprPal, TRUE, FALSE, FALSE));
    e->exT = 28;           // 7 pasos (frames 0,0,1,2,3,4,5) x 4 ticks
}
static const u8 EXSEQ[7] = { 0, 0, 1, 2, 3, 4, 5 };

// ---------------- HUD (original: tileset1 + supertiles hud_*, plano A, PAL3) ----------------
#define HP_MAX        10
#define INVULN_FRAMES 60
#define HUD_TILE_BASE TILE_USER_INDEX
#define BG_TILE_BASE  (TILE_USER_INDEX + HUD_NTILES)
#ifdef TEST_LONGSHOT
static bool longShot = TRUE;            // objeto 10 del original (TABLA_OBJETOS+10 == 0): disparo largo
#else
static bool longShot = FALSE;           // por defecto el disparo es corto; el objeto lo alarga
#endif
static u8  carried = 0xFF;              // objeto que lleva el heroe (lata, valvula...); 0xFF = ninguno
static u32 score = 0, hiScore = 0;     // en unidades de 100 puntos (el original imprime 4 digitos + "00")
static const u8 BARRA_VIDA[HP_MAX] = { 0, 0, 0, 1, 1, 1, 1, 2, 2, 2 };   // Barra_vida: rojo, ambar, verde

static void hudPut(u16 tile, u16 x, u16 y)
{
    SYS_disableInts();      // la HInt de la paleta toca el VDP: proteger el acceso
    VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL3, FALSE, FALSE, FALSE, HUD_TILE_BASE + tile), x, y);
    SYS_enableInts();
}

static void hudInit(void)
{
    PAL_setPalette(PAL3, hud_pal, DMA);
    VDP_loadTileData((const u32*) hud_tiles, HUD_TILE_BASE, HUD_NTILES, DMA);
    for (u16 r = 0; r < HUD_ROWS; r++)
        for (u16 c = 0; c < HUD_COLS; c++) hudPut(hud_map[r * HUD_COLS + c], c, r + 1);   // fila original r -> fila MD r+1
}

static void hudNumber(u32 v, const u16* digits, u16 row)
{
    for (s8 i = 3; i >= 0; i--) { hudPut(digits[v % 10], 27 + i, row); v /= 10; }
}

static void hudUpdate(u8 hp)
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

// ---------------- sonido (PSG) ----------------
// Reproductor Arkos del original ejecutado en Python (tools/arkos.py) y convertido a PSG (tools/export_md_sound.py):
// musica y efectos son flujos de registros prerenderizados a 50 Hz; la HInt los reproduce a 50 Hz reales en PAL y en NTSC.
// Un efecto ocupa el canal de tono que tenia en el original (silencia a la musica en ese canal) y, si usa ruido, el canal de ruido.
enum { FX_DISPARO_PROTA, FX_SALTO, FX_ATERRIZAJE, FX_EXP_PEQUENA, FX_EXP_GRANDE, FX_DISP_ARTEFACTO, FX_DISP_BIOLOGICO, FX_IMP_ART_CERRADO,
       FX_IMP_ART_ABIERTO, FX_IMP_BIOLOGICO, FX_IMP_DISP_PROTA, FX_IMP_ENEM_PROTA, FX_ABRE_PUERTA, FX_COGER_OBJETO, FX_USAR_OBJETO,
       FX_MENU_ESC, FX_MENU_OPCION, FX_TEXTO, FX_PRESS_FIRE, FX_DISPARO_PROTA_L, FX_EXP_HEROE };
static const SongDef* sSong = NULL;
static u16 sPos = 0;
static const SongDef* sSongReq = NULL;          // cancion pedida: la carga soundTick (el YM solo se toca desde la HInt)
static volatile bool sSongStop = FALSE, sFxStop = FALSE;
static bool mKeyed[3] = { FALSE, FALSE, FALSE };
static u16 mFr[3] = { 0xFFFF, 0xFFFF, 0xFFFF };
static u8 mTl[3] = { 0xFF, 0xFF, 0xFF };

// Efectos en FM (YM2612): canales 4 y 5 del chip (0 y 1 aqui), asi no cortan a la musica del PSG. Cada efecto lleva su frecuencia y nivel por
// fotograma (4 bytes: freq u16 = bloque<<11 | F-number, TL, ruido PSG). Todas las escrituras al YM se hacen en soundTick (HInt): fxPlay solo encola.
typedef struct { u8 fbAlg; u8 op[4][6]; } FmPatch;      // por operador: DT|MUL, TL, RS|AR, AM|D1R, D2R, SL|RR
static const FmPatch fmPatches[6] = {
    // 0 "lead": algoritmo 4 (dos pares modulador->portadora), portadoras a 1x y 2x
    { (3 << 3) | 4, { { 0x01, 34, 31, 0, 0, 0x0F }, { 0x01, 0, 31, 0, 0, 0x0F }, { 0x02, 40, 31, 0, 0, 0x0F }, { 0x02, 10, 31, 0, 0, 0x0F } } },
    // 1 grave metalico (explosiones, aterrizaje, puerta): mas realimentacion y modulacion
    { (7 << 3) | 4, { { 0x01, 18, 31, 0, 0, 0x0F }, { 0x01, 0, 31, 0, 0, 0x0F }, { 0x03, 22, 31, 0, 0, 0x0F }, { 0x01, 6, 31, 0, 0, 0x0F } } },
    // 2 campana (coger/usar objeto): moduladores inarmonicos
    { (0 << 3) | 4, { { 0x07, 38, 31, 0, 0, 0x0F }, { 0x01, 0, 31, 0, 0, 0x0F }, { 0x05, 44, 31, 0, 0, 0x0F }, { 0x02, 8, 31, 0, 0, 0x0F } } },
    // 3 bajo (musica): la modulacion decae tras cada nota (pulso con cuerpo)
    { (5 << 3) | 4, { { 0x01, 26, 31, 10, 0, 0x58 }, { 0x01, 0, 31, 0, 0, 0x0F }, { 0x01, 30, 31, 8, 0, 0x58 }, { 0x01, 8, 31, 0, 0, 0x0F } } },
    // 4 lead (musica): brillante, portadoras a 1x y 2x con modulacion que decae
    { (4 << 3) | 4, { { 0x01, 30, 31, 6, 0, 0x48 }, { 0x01, 0, 31, 0, 0, 0x0F }, { 0x02, 36, 31, 6, 0, 0x48 }, { 0x02, 12, 31, 0, 0, 0x0F } } },
    // 5 pad/arpegio (musica): casi sinusoidal, con un par desafinado para dar cuerpo
    { (2 << 3) | 4, { { 0x01, 46, 31, 0, 0, 0x0F }, { 0x01, 0, 31, 0, 0, 0x0F }, { 0x31, 50, 31, 0, 0, 0x0F }, { 0x31, 6, 31, 0, 0, 0x0F } } },
};
static const u8 fxPatch[NUM_FX] = { 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 1, 2, 2, 0, 0, 0, 0, 0, 1 };
static const FxDef* fmFx[2] = { NULL, NULL };
static u16 fmPos[2] = { 0, 0 };
static bool fmKeyOn[2] = { FALSE, FALSE };
static u8 fmPat[2] = { 0, 0 };
static volatile u8 fmQ[4];
static volatile u8 fmQh = 0, fmQt = 0;

static void fxPlay(u8 id) { u8 h = fmQh; if (((h + 1) & 3) != fmQt) { fmQ[h] = id; fmQh = (h + 1) & 3; } }
static void songPlay(const SongDef* sg) { sSongStop = FALSE; sSongReq = sg; }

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
    const u8* m = NULL;
    if (sSong) { m = sSong->data + (u32)sPos * 10; if (++sPos >= sSong->frames) sPos = sSong->loopTo; }
    u8 nz = 0xF0;
    if (m)
        for (u8 c = 0; c < 3; c++)
        {
            const u8* f = m + c * 3;
            u16 fr = f[0] | (f[1] << 8); u8 tl = f[2] & 0x7F; bool retrig = (f[2] & 0x80) != 0;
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
    if (m) nz = m[9];
    // --- efectos (FM + ruido PSG) ---
    for (u8 c = 0; c < 2; c++)
    {
        if (!fmFx[c]) continue;
        const u8* f = fmFx[c]->data + (u32)fmPos[c] * 4;
        u16 fr = f[0] | (f[1] << 8); u8 tl = f[2];
        const FmPatch* p = &fmPatches[fmPat[c]];
        YM2612_writeReg(1, 0xA4 + c, fr >> 8); YM2612_writeReg(1, 0xA0 + c, fr & 255);
        u16 t2 = p->op[1][1] + tl, t4 = p->op[3][1] + tl;
        YM2612_writeReg(1, 0x40 + 8 + c, t2 > 127 ? 127 : t2); YM2612_writeReg(1, 0x40 + 12 + c, t4 > 127 ? 127 : t4);
        if (!fmKeyOn[c]) { YM2612_writeReg(0, 0x28, 0xF4 + c); fmKeyOn[c] = TRUE; }
        if ((f[3] >> 4) != 0xF) nz = f[3];
        if (++fmPos[c] >= fmFx[c]->frames) { YM2612_writeReg(0, 0x28, 0x04 + c); fmFx[c] = NULL; }
    }
    if (!bus) Z80_releaseBus();
    PSG_setNoise((nz & 4) ? PSG_NOISE_TYPE_WHITE : PSG_NOISE_TYPE_PERIODIC, nz & 3); PSG_setEnvelope(3, nz >> 4);
}
static void soundStop(void)          // solo marca: el YM lo toca unicamente soundTick (HInt), para no mezclar accesos
{
    sSongReq = NULL; sSongStop = TRUE; sFxStop = TRUE;
    fmQh = fmQt = 0;
    PSG_reset();
}
// nombres antiguos (se usan en muchos sitios): ahora disparan los efectos del original
static void sfxBoom(void) { fxPlay(FX_EXP_GRANDE); }
static void sfxShot(void) { fxPlay(longShot ? FX_DISPARO_PROTA_L : FX_DISPARO_PROTA); }
static void sfxPick(void) { fxPlay(FX_COGER_OBJETO); }
static void sfxUpdate(void) { }                          // el reproductor avanza en frameEnd()

// ---------------- pantallas ----------------
static void clearActors(void)
{
    for (u8 i = 0; i < MAX_ENEMIES; i++)
    {
        Enemy* e = &enemies[i];
        if (e->spr) { SPR_releaseSprite(e->spr); e->spr = NULL; }
        if (e->ex)  { SPR_releaseSprite(e->ex);  e->ex = NULL; }
        if (e->ft)  { SPR_releaseSprite(e->ft);  e->ft = NULL; }
        e->alive = FALSE;
    }
    for (u8 i = 0; i < MAX_BULLETS; i++)
        if (bullets[i].st) { SPR_releaseSprite(bullets[i].spr); bullets[i].st = 0; }
    for (u8 i = 0; i < MAX_EBULLETS; i++)
        if (ebullets[i].on) { SPR_releaseSprite(ebullets[i].spr); ebullets[i].on = FALSE; }
}

static u16 rndRange(u16 a, u16 b) { return a + random() % (b - a + 1); }

static u8 ebFree(void) { u8 n = 0; for (u8 i = 0; i < MAX_EBULLETS; i++) if (!ebullets[i].on) n++; return n; }
static EBullet* ebNew(s16 sx, s16 sy)
{
    for (u8 j = 0; j < MAX_EBULLETS; j++)
    {
        EBullet* eb = &ebullets[j];
        if (eb->on) continue;
        eb->on = TRUE; eb->kind = 0; eb->pi = 0; eb->sgn = 1; eb->x = sx; eb->y = sy; eb->fx = (s32)sx << 8; eb->fy = (s32)sy << 8; eb->vx = eb->vy = 0;
        eb->spr = SPR_addSprite(&bala, sx, sy, TILE_ATTR(sprPal, TRUE, FALSE, FALSE));
        SPR_setAutoAnimation(eb->spr, FALSE); SPR_setFrame(eb->spr, 5);
        return eb;
    }
    return NULL;
}
// disparo dirigido al centro del heroe (H Disparo.asm: linea recta hasta donde estaba); (hx,hy) = esquina del heroe
static bool ebAimed(s16 sx, s16 sy, s16 hx, s16 hy)
{
    EBullet* eb = ebNew(sx, sy);
    if (!eb) return FALSE;
    s32 dx = (s32)(hx + 12) - sx, dy = (s32)(hy + 12) - sy;
    s32 ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
    s32 dist = (ax > ay ? ax : ay) + (ax > ay ? ay : ax) / 2; if (dist < 1) dist = 1;      // modulo aproximado
    eb->vx = dx * EBULLET_SPEED * 256 / dist; eb->vy = dy * EBULLET_SPEED * 256 / dist;
    return TRUE;
}

// impacto de una bala del heroe en un enemigo (comprobaciones de colision_Disparos del original)
static bool enemyHit(Enemy* e)            // TRUE si ha muerto (puntos: refrescar el HUD)
{
    bool vulnerable = (e->type == EN_BABOSA) || (e->type == EN_DISPARADOR) || (e->type == EN_PLANTA) || (e->type == EN_ALMEJA && e->ph != 0) || (e->type == EN_TORRETA && e->ph == 0) || (e->type == EN_PULPO) || (e->type == EN_BOMBONA);   // ranas, almeja dificil, torreta girando: la bala se absorbe
    if (!vulnerable) { fxPlay(FX_IMP_ART_CERRADO); return FALSE; }          // la bala se absorbe
    if (--e->hp != 0) { enFlash(e, TRUE); fxPlay((e->type == EN_DISPARADOR || e->type == EN_TORRETA || e->type == EN_BOMBONA) ? FX_IMP_ART_ABIERTO : FX_IMP_BIOLOGICO); return FALSE; }
    killEnemy(e);
    score += (e->type == EN_TORRETA) ? 10 : (e->type == EN_PLANTA) ? 3 : (e->type == EN_PULPO) ? 5 : (e->type == EN_BOMBONA) ? 0 : (e->type == EN_ALMEJA || e->type == EN_DISPARADOR) ? 4 : 1;   // PUNTOS_*
    if (score > hiScore) hiScore = score;
    return TRUE;
}

static void restoreStatic(const StaticDef* st)          // vuelve a pintar el fondo bajo el objeto
{
    if (st->kind == 3 || st->kind == 6 || st->kind == 9 || st->kind == 10) return;          // invisibles: no hay nada que repintar
    for (u8 r = 0; r < st->h; r++)
        for (u8 c = 0; c < st->w; c++)
        {
            u16 e = cur->rest[st->rest + r * st->w + c];
            { SYS_disableInts(); VDP_setTileMapXY(BG_B, (e & 0xE000) | (BG_TILE_BASE + (e & 0x1FFF)), st->col + c, st->row + r); SYS_enableInts(); }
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

// El retrato del heroe del HUD es un sprite (PAL2) y no debe parpadear: la paleta de sprites se oscurece solo por debajo
// del HUD, con una interrupcion de linea (HInt) en la linea 40; en el vblank se restaura la paleta normal.
// Pantallas con efecto de luz (18-21 parpadeo, 27-29 penumbra): el fondo usa SOLO la paleta 0 (export_md_world.py), la paleta 1 es la del heroe y los sprites del juego
// van en ella; asi se oscurecen todos a la vez en el vblank (sin HInt) y el retrato del HUD (paleta 2) no parpadea.
#define IS_LIGHT_SCREEN(n) (((n) >= 18 && (n) <= 21) || ((n) >= 27 && (n) <= 29))
static volatile bool palPending = FALSE, palDark = FALSE, palFlash = FALSE;
static u16 flashPal[2][16];         // paleta clara del destello del jefe (se escribe en el vblank, como la luz)
static volatile u8 hintN = 0;
#define HUD_LINES 48        // la HInt cae justo bajo el HUD (la zona de juego empieza en la linea 48): asi la escritura de paleta no ensucia el marco del HUD

static volatile u16 sHintAcc = 0;
static u16 sHintRate = 240;      // HInt por segundo: 4 por fotograma (224 / 48) x 60 (NTSC) o 50 (PAL)

HINTERRUPT_CALLBACK hintCb(void)
{
    sHintAcc += 50;                                   // el sonido avanza a 50 Hz: una de cada 4,8 (4 en PAL) HInt
    if (sHintAcc >= sHintRate) { sHintAcc -= sHintRate; soundTick(); }
    hintN = (hintN >= 4) ? 0 : hintN + 1;                                  // 5 interrupciones por fotograma (cada 40 lineas)
}

// Inicio del vblank (exacto, en la VInt): reinicia la cuenta de HInt y restaura la paleta de sprites que oscurecio la HInt. Antes se hacia en frameEnd(),
// que corre tarde si el fotograma se alarga y desajustaba en que linea escribia la HInt (puntos de basura sobre el HUD).
static void vintCb(void)
{
    hintN = 0;
}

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

static void frameEnd(void)
{
    SYS_doVBlankProcess();
    if (ntsc && ++ntscN >= 5) { ntscN = 0; SYS_doVBlankProcess(); }
    // Paletas: SIEMPRE en el vblank y por CPU justo despues del proceso de vblank (cambiarlas con el haz dibujando o encolarlas por DMA detras de los tiles de
    // sprites dejaba puntos de basura sobre el HUD en el parpadeo de la luz)
    bool wrote = palPending;
    if (palPending)
    {
        if (palFlash) { PAL_setPalette(PAL0, flashPal[0], CPU); PAL_setPalette(PAL1, flashPal[1], CPU); }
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
    if (snowOn && ++snowT >= 2)
    {
        snowT = 0; snowStep = (snowStep + 1) & 7;
        normPal[1] = snowPal[snowStep];
        SYS_disableInts(); PAL_setPalette(PAL1, snowPal[snowStep], CPU); SYS_enableInts();
    }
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

// modo depuracion (START): muestra el numero de pantalla (2 digitos, fuente roja) en la fila 4 del HUD, cols 34-35
#ifdef TEST_DBG
static bool dbgScreen = TRUE;
#else
static bool dbgScreen = FALSE;
#endif
static void dbgDraw(void)
{
    for (u8 k = 0; k < 2; k++)
    {
        u16 t = dbgScreen ? hud_font['0' - 32 + (k ? curN % 10 : curN / 10)] : hud_map[3 * HUD_COLS + 34 + k];
        hudPut(t, 34 + k, 4);
    }
}
static bool god = FALSE;           // boton C: modo invulnerable (pruebas); se reinicia en cada partida
static void godDraw(void) { hudPut(god ? hud_font['G' - 32] : hud_map[3 * HUD_COLS + 37], 37, 4); }

// crea el enemigo i de la pantalla actual (sprite incluido)
static void spawnEnemy(u8 i)
{
    Enemy* e = &enemies[i];
    if (curN == 41 && !bossOn) { e->alive = FALSE; return; }      // jefe: las torretas se lanzan tras el texto de la sala
    const EnemyDef* d = &cur->en[i];
        if (d->type == 13 && (taken & (1UL << 8))) { e->alive = FALSE; return; }      // bombona: si la puerta ya esta abierta no aparece (Update_Bombona)
        e->alive = TRUE; e->x = d->x; e->y = d->y;
        static const u8 TYPE_MAP[14] = { EN_BABOSA, EN_RANA, EN_ALMEJA, EN_ALMEJA_D, EN_ALMEJA, EN_ALMEJA_D, EN_DISPARADOR, EN_RANAS, EN_PLANTA, EN_TORRETA, EN_TORRETA, EN_PULPO, EN_PULPO, EN_BOMBONA };
        e->type = TYPE_MAP[d->type]; e->vert = (d->type == 4 || d->type == 5);
        e->w = 16; e->h = (e->type == EN_ALMEJA || e->type == EN_ALMEJA_D || e->type == EN_PLANTA || e->type == EN_TORRETA || e->type == EN_PULPO || e->type == EN_BOMBONA) ? 16 : 8;      // pulpo: solo la cabeza (16x16) choca y recibe balas; los pies son decorativos, como en el original
        if (e->vert) { e->min = e->y; e->max = e->y + d->range; }
        else         { e->min = e->x; e->max = e->x + d->range; }   // el original siempre arranca hacia la derecha / abajo
        e->dir = (e->type == EN_DISPARADOR) ? d->dir : 1; e->hp = ENEMY_HP; e->t = 0; e->ex = NULL; e->ph = 0; e->step = 0;
        e->cad = d->cad; e->fl = 0; e->frm = 0; e->tm = 0; e->acc = 0;
        if (e->type == EN_RANA) { e->hp = 1; e->cd = rndRange(25, 125); }
        else if (e->type == EN_DISPARADOR) { e->hp = 4; e->cd = d->cad; }
        else if (e->type == EN_ALMEJA || e->type == EN_ALMEJA_D) e->cd = rndRange(125, 200);
        else if (e->type == EN_RANAS)
        {
            static const u8 FARR0[29] = { 96,88,80,72,64,56,48,40,32,24,16,0,0,0,0,0,0,0,16,24,32,40,48,56,64,72,80,88,96 };
            e->cd = d->cad; e->acc = d->range; e->min = e->y; e->hp = 1;
            e->ji = 0; for (u8 q = 0; q < 29; q++) if (FARR0[q] == d->range) { e->ji = q; break; }      // indice de inicio del salto = altura
        }
        else if (e->type == EN_BOMBONA) e->hp = 1;
        else if (e->type == EN_PULPO) { e->hp = 4; e->t = (d->type == 12); e->cd = rndRange(100, 150); }     // t = 1: dispara
        else if (e->type == EN_PLANTA) { e->hp = 3; e->cd = rndRange(0, 75) + d->cad; }
        else if (e->type == EN_TORRETA) { e->hp = (d->type == 10) ? 1 : 5; e->cd = rndRange(0, 50) + d->cad; }
        e->spr = SPR_addSprite(e->type == EN_RANA ? &rana : enDef(e->type, FALSE), e->x, e->y, TILE_ATTR(sprPal, TRUE, FALSE, FALSE));
        SPR_setAutoAnimation(e->spr, FALSE);
        if (e->type == EN_PULPO)
        {
            e->ft = SPR_addSprite(&pulpo_aba, e->x, e->y + 16, TILE_ATTR(sprPal, TRUE, FALSE, FALSE));
            SPR_setAutoAnimation(e->ft, FALSE);
        }
        enFrame(e, (e->type == EN_ALMEJA || e->type == EN_ALMEJA_D) ? 3 : 0);
}

static void loadScreen(u8 n)
{
    clearActors();
    SPR_update();
    sprPal = IS_LIGHT_SCREEN(n) ? PAL1 : PAL2;
    if (gHeroSpr) SPR_setPalette(gHeroSpr, sprPal);
    VDP_setEnable(FALSE);
    cur = &screens[n]; curN = n; suppressed = 0;
    PAL_setPalette(PAL0, cur->pal[0], CPU);
    PAL_setPalette(PAL1, cur->pal[1], CPU);
    // tiles por DMA desde la ROM (datos const: la DMA lee directamente de ahi) y el mapa fila a fila con autoincremento
    // (antes 1120 VDP_setTileMapXY sueltos: ~5,5 fotogramas por pantalla)
    VDP_loadTileData((const u32*) cur->tiles, BG_TILE_BASE, cur->ntiles, DMA);
    VDP_setTileMapDataRectEx(BG_B, cur->map, BG_TILE_BASE, 0, 0, 40, 28, 40, CPU);
    for (u8 i = 0; i < cur->nSt; i++)
        if (taken & (1UL << cur->st[i].id)) restoreStatic(&cur->st[i]);
    for (u8 i = 0; i < cur->nEn && i < MAX_ENEMIES; i++) spawnEnemy(i);
    initLight(n);
    PAL_setPalette(PAL0, palDark ? darkPal[0] : normPal[0], CPU); PAL_setPalette(PAL1, palDark ? darkPal[1] : normPal[1], CPU); PAL_setPalette(PAL2, normPal[2], CPU); palPending = FALSE;   // pantalla apagada: se puede escribir ya
    snowOn = (n == 1 || n == 2 || n == 3 || n == 4 || n == 5 || n == 6 || n == 17 || n == 26); snowStep = 0; snowT = 0;
    beamOn = cur->beam; beamT = 0; beamYel = FALSE;      // la paleta exportada ya trae el naranja en el indice 15
    if (dbgScreen) dbgDraw();
    VDP_setEnable(TRUE);
}

// ---------------- textos del protagonista (original: Pinta_HUD_Texto + Espera_HUD_Tecla) ----------------
// El texto sustituye la zona central del HUD (cols 5..38) por el panel de relleno, escribe 3 lineas letra a letra
// (2 frames por letra, 25 tras . : , ! ?) con un chasquido por letra, y espera a que se pulse una tecla (triangulo parpadeante).
static const char* const TEXTO_1[3] = { "IT LOOKS LIKE AN OLD ABANDONED", "NAZI BASE, AND WHATEVER HAPPENS", "HERE DOES NOT SEEM NICE." };
static const char* const TEXTO_2[3] = { "THIS SECURITY DOOR WORKS BY", "ELECTRONIC OPENING, BUT IT SEEMS", "THE BASE IS RUNNING OUT OF POWER." };
static const char* const TEXTO_3[3] = { "THIS ENGINE HAS A BROKEN VALVE.", "MAYBE IN THE COMMUNICATIONS ROOM", "I CAN FIND A SPARE." };
static const char* const TEXTO_4[3] = { "I'M NOT SURE HOW TO OPEN THIS", "DOOR. MAYBE IF I COULD DESTROY", "THE OPENING ENGINE." };
static const char* const TEXTO_5[3] = { "HOLY GOD! I THINK I'VE REACHED THE", "COMMAND CENTER OF THESE CREATURES.", "I FEEL THE GELID LOOK OF HIS EYE." };
static const char* const TEXTO_6[3] = { "I CAN NOT LET THESE HORRORS GET", "OUT OF HERE. I HAVE TO PUT AN END", "TO ALL THIS HERE AND NOW." };
static const char* const TEXTO_7[3] = { "THIS IS THE END, BUT I LEAVE THIS", "WORLD WITH THE SATISFACTION OF", "HAVING SENT ALL THIS TO THE HELL." };
static const char* const* const TEXTOS[] = { NULL, TEXTO_1, TEXTO_2, TEXTO_3, TEXTO_4 };      // indice = numero de TEXTO_n

static void waitFrames(u8 n) { while (n--) frameEnd(); }

static void hudPanel(bool fill)         // fill: panel liso de texto; si no, restaura los marcos originales (cols 5..38)
{
    for (u8 r = 0; r < HUD_ROWS; r++)
        for (u8 c = 5; c <= 38; c++)
            hudPut(hud_map[r * HUD_COLS + (fill ? 2 : c)], c, r + 1);
    if (!fill) { if (dbgScreen) dbgDraw(); if (god) godDraw(); }     // el marco original las borra: volver a pintar las marcas de depuracion
}

static void showText(const char* const* lines)
{
    hudPanel(TRUE);
    for (u8 l = 0; l < 3; l++)
    {
        const char* s = lines[l];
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

// Abre una puerta: sube por el techo de 8 en 8 px dejando ver el fondo (original: Scroll_Puerta)
static void openDoor(const StaticDef* d)
{
    fxPlay(FX_ABRE_PUERTA);
    for (u8 k = 1; k <= d->h; k++)
    {
        for (u8 r = 0; r < d->h; r++)
            for (u8 c = 0; c < d->w; c++)
            {
                u16 e = (r < d->h - k) ? cur->map[(d->row + r + k) * 40 + d->col + c] : cur->rest[d->rest + r * d->w + c];
                { SYS_disableInts(); VDP_setTileMapXY(BG_B, (e & 0xE000) | (BG_TILE_BASE + (e & 0x1FFF)), d->col + c, d->row + r); SYS_enableInts(); }
            }
        waitFrames(8);
    }
    taken |= 1UL << d->id;
}

// ---------------- jefe de la pantalla 41 (H Boss.asm) ----------------
// El cuerpo del jefe es un decorado (stile 'boss'); su "sprite5" es solo la caja de impactos (30 vidas). Hasta leer TEXTO_5/6 no hay
// torretas ni jefe vulnerable. Al llegar a 0 vidas: explosiones aleatorias con temblor, TEXTO_7, pantalla final.
static u16 lightenW(u16 w)
{
    u16 r = (w >> 1) & 7, g = (w >> 5) & 7, b = (w >> 9) & 7;
    if (!(r | g | b)) return w;                                   // el negro se mantiene (TINTAS_FLASH conserva la tinta 0)
    r += (8 - r) / 3 + (r ? 1 : 0); g += (8 - g) / 3 + (g ? 1 : 0); b += (8 - b) / 3 + (b ? 1 : 0);
    return (u16)(((b > 7 ? 7 : b) << 9) | ((g > 7 ? 7 : g) << 5) | ((r > 7 ? 7 : r) << 1));
}
static void bossFlashPal(bool on)          // paleta clara del fondo (TINTAS_FLASH, 3 frames del original)
{
    if (!on) { applyPal(lightMode == 2); return; }
    // se escribe en el vblank (frameEnd): cambiar la CRAM con el haz dibujando deja puntos de basura en consola
    for (u8 p = 0; p < 2; p++) for (u8 k = 0; k < 16; k++) flashPal[p][k] = lightenW(normPal[p][k]);
    palFlash = TRUE; palPending = TRUE;
}

static void bossStart(void)                // activa_enemigos_boss: las 4 torretas aparecen una a una (40 frames y explosion entre cada una)
{
    bossOn = TRUE;
    for (u8 i = 0; i < cur->nEn && i < MAX_ENEMIES; i++)
    {
        spawnEnemy(i); sfxBoom();
        for (u8 f = 0; f < 40; f++) { sfxUpdate(); SPR_update(); frameEnd(); }
    }
}

static void bossShake(u16 f) { VDP_setHorizontalScroll(BG_B, (f & 1) ? 4 : 0); }

static void endText(const char* s, u8 col, u8 row)          // Imprime_Texto del final (fuente roja)
{
    for (u8 i = 0; s[i]; i++) if (s[i] != ' ') hudPut(hud_font[s[i] - 32], col + i, row);
}

static Sprite *gPortrait = NULL;
static bool gameOver = FALSE;      // la partida ha terminado (muerte o final): el bucle principal vuelve al titulo

static void endScreen(void)                // pantalla 50 + textos finales, sin HUD; con una tecla reinicia
{
    SPR_setVisibility(gHeroSpr, HIDDEN); SPR_setVisibility(gPortrait, HIDDEN);
    loadScreen(50);
    SYS_disableInts(); VDP_clearPlane(BG_A, TRUE); SYS_enableInts();        // fuera el HUD (el logo queda libre)
    endText("YOU HAVE MANAGED TO PUT AN END", 5, 13);
    endText("TO A TERRIBLE THREAT", 10, 14);
    endText("BY GIVING YOUR OWN LIFE", 8, 15);
    endText("YOU ARE A TRUE HERO!", 10, 17);
    endText("OPERATION ALEXANDRA ENDS HERE", 5, 20);
    for (u8 g = 0; g < 9; g++) hudPut(hud_gameover[g], 16 + g, 23);
    SPR_update();
    waitFrames(30);
#ifdef TEST_NOWAIT
    for (;;) frameEnd();
#endif
    while (JOY_readJoypad(JOY_1) & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START)) frameEnd();
    while (!(JOY_readJoypad(JOY_1) & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START))) frameEnd();
    gameOver = TRUE;
}

static void bossEnding(Sprite* heroSpr, u8 hp)    // ending (H Boss.asm)
{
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
            VDP_setHorizontalScroll(BG_B, 0); SPR_update(); waitFrames(2);
            showText(TEXTO_7);                                       // espera una tecla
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
                    if (ex_t[k] == 0) { SPR_setVisibility(ex[k], VISIBLE); sfxBoom(); }
                    u8 step = ex_t[k] / 4;
                    if (step >= 7)                                   // nueva_posicion_ee
                    {
                        SPR_setPosition(ex[k], XR[k][0] + random() % (XR[k][1] - XR[k][0]), 48 + random() % 144);
                        ex_t[k] = 0; step = 0; sfxBoom();
                    }
                    SPR_setFrame(ex[k], EXSEQ[step]);
                }
            sfxUpdate(); SPR_update(); frameEnd();
        }
    }
    VDP_setHorizontalScroll(BG_B, 0);
    // puntos: vida restante + PUNTOS_BOSS (50)
    score += 50 + hp; if (score > hiScore) hiScore = score;
    endScreen();
}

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

// ---------------- puntuacion maxima en SRAM ----------------
// 12 bytes en la SRAM de la cartucho (cabecera con "RA"): marca "OPA1", puntuacion, y su complemento (si no cuadra, se ignora). Se guarda al acabar la partida y al pausar.
#define SRAM_MAGIC 0x4F504131UL
static u32 hiSaved = 0;
static void hiLoad(void)
{
    SRAM_enableRO();
    if (SRAM_readLong(0) == SRAM_MAGIC && SRAM_readLong(8) == ~SRAM_readLong(4) && SRAM_readLong(4) <= 9999UL) hiScore = SRAM_readLong(4);
    SRAM_disable();
    hiSaved = hiScore;
}
static void hiSave(void)
{
    if (hiScore == hiSaved) return;
    SRAM_enable();
    SRAM_writeLong(0, SRAM_MAGIC); SRAM_writeLong(4, hiScore); SRAM_writeLong(8, ~hiScore);
    SRAM_disable();
    hiSaved = hiScore;
}

// ---------------- pausa (original: Pinta_HUD_Input_Fin, menu PAUSE / CONTINUE / EXIT en el HUD) ----------------
// Como el original: todo el HUD es un unico panel (marco izquierdo + relleno hasta la col 37, sin retrato), PAUSE en morado en (fila 1, col 11)
// y las opciones en (filas 2-3, col 18): la elegida en COLOR_ROJO2 con el triangulo delante, la otra en COLOR_ROJO1. Filas MD = filas del original + 1.
static void pauseWord(const char* s, const u16* az, u8 col, u8 row)        // az: fuente A..Z (NULL = hud_font, rojo2)
{
    for (u8 i = 0; s[i]; i++) hudPut(az ? az[s[i] - 'A'] : hud_font[s[i] - 32], col + i, row);
}
static void pauseDraw(u8 sel, bool full)
{
    if (full)
    {
        if (gPortrait) SPR_setVisibility(gPortrait, HIDDEN);
        for (u8 r = 0; r < HUD_ROWS; r++)
            for (u8 c = 2; c <= 37; c++) hudPut(hud_map[r * HUD_COLS + 2], c, r + 1);       // relleno (Pinta_Relleno_HUD x18 desde la col 2)
        pauseWord("PAUSE", hud_font_pur, 11, 2);
    }
    pauseWord("CONTINUE", sel == 0 ? NULL : hud_font_r1, 18, 3);
    pauseWord("EXIT", sel == 1 ? NULL : hud_font_r1, 18, 4);
    for (u8 k = 0; k < 2; k++) hudPut(sel == k ? hud_tri[0] : hud_map[1 * HUD_COLS + 2], 17, 3 + k);
}
static void pauseClose(void)              // vuelve el HUD de juego (Pinta_HUD_Juego)
{
    for (u8 r = 0; r < HUD_ROWS; r++)
        for (u8 c = 0; c < HUD_COLS; c++) hudPut(hud_map[r * HUD_COLS + c], c, r + 1);
    if (gPortrait) SPR_setVisibility(gPortrait, VISIBLE);
    if (dbgScreen) dbgDraw();
    if (god) godDraw();
}
static bool pauseMenu(void)         // TRUE = salir al titulo
{
    const u16 OK = BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START;
    u8 sel = 0; u16 prev = 0xFFFF;
    fxPlay(FX_MENU_ESC);
    pauseDraw(sel, TRUE);
    SPR_update();
    for (;;)
    {
        frameEnd();
        u16 j = JOY_readJoypad(JOY_1), edge = j & ~prev; prev = j;
        if (edge & (BUTTON_UP | BUTTON_DOWN)) { sel ^= 1; fxPlay(FX_MENU_OPCION); pauseDraw(sel, FALSE); }
        if (edge & BUTTON_START) { sel = 0; break; }          // ESC del original: siempre CONTINUE
        if (edge & OK) break;
    }
    fxPlay(FX_MENU_ESC);
    hiSave();
    while (JOY_readJoypad(JOY_1) & OK) frameEnd();
    pauseClose();
    return sel == 1;
}

// estado de una partida nueva (el original lo inicializa al pulsar fuego en el menu; la puntuacion maxima se conserva)
static void resetGame(void)
{
    taken = 0; suppressed = 0; carried = 0xFF;
#ifdef TEST_LONGSHOT
    longShot = TRUE;
#else
    longShot = FALSE;
#endif
    score = 0;
    bossOn = FALSE; bossDying = FALSE; bossHp = 30; bossFlashT = 0; shakeT = 0;
    god = FALSE;
    soundStop();
    gameOver = FALSE;
}

// ---------------- pantalla de titulo (original: PANTALLA_MENU, Ppal.asm inicio_menu + Pinta_texto_Menu) ----------------
// Pantalla 0 (logo, sin HUD) con textos de colores en el plano A (fuentes de title_data en PAL2: 0 verde, 1 morado, 2 rojo1, 3 rojo2).
#define TITLE_TILE_BASE (BG_TILE_BASE + 160)
static u16 titleBase = TITLE_TILE_BASE;      // la pantalla de carga carga la fuente en otro sitio
static void titleText(const char* t, u8 col, u8 row, u8 color)
{
    for (u8 i = 0; t[i]; i++)
    {
        char c = t[i]; u8 k;
        if (c == ' ') k = 0; else if (c >= 'A' && c <= 'Z') k = 1 + c - 'A'; else if (c >= '0' && c <= '9') k = 27 + c - '0'; else if (c == ':') k = 37; else continue;
        SYS_disableInts();
        VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL2, FALSE, FALSE, FALSE, titleBase + title_font[color][k]), col + i, row);
        SYS_enableInts();
    }
}
static void titleNumber(u32 v, u8 col, u8 row, u8 color)      // 4 digitos + "00" fijos (puntuacion en unidades de 100)
{
    char b[8]; for (s8 i = 3; i >= 0; i--) { b[(u8)i] = '0' + v % 10; v /= 10; } b[4] = '0'; b[5] = '0'; b[6] = 0;
    titleText(b, col, row, color);
}
static void titlePress(bool on)
{
    if (on) titleText("PRESS FIRE TO PLAY", 11, 11, 3);
    else titleText("                  ", 11, 11, 3);       // fondo negro sin texto
}

static void titleScreen(void)
{
    clearActors(); SPR_update();
    SPR_reset(); gHeroSpr = NULL; gPortrait = NULL;
    soundStop(); songPlay(&song_menu);
    loadScreen(0);
    SYS_disableInts();
    VDP_clearPlane(BG_A, TRUE);
    PAL_setPalette(PAL2, title_pal, CPU);
    titleBase = TITLE_TILE_BASE;
    VDP_loadTileData((const u32*) title_tiles, TITLE_TILE_BASE, TITLE_NTILES, CPU);
    VDP_setHorizontalScroll(BG_B, 0);
    SYS_enableInts();
    titleText("BEST SCORE:", 11, 7, 0);  titleNumber(hiScore, 23, 7, 0);
    titleText("LAST SCORE:", 11, 8, 2);  titleNumber(score, 23, 8, 2);
    titlePress(TRUE);
    titleText("COPYRIGHT 2018", 10, 21, 1);
    titleText("PROGRAM", 5, 13, 1);   titleText("JGNAVARRO", 4, 14, 2);
    titleText("GFX", 16, 13, 1);       titleText("AZICUETANO", 16, 14, 2);
    titleText("SOUND", 30, 13, 1);     titleText("MCKLAIN", 29, 14, 2);
    titleText("MD VERSION KAPITOSTES 2026", 7, 19, 3);
    titleText("TESTING", 17, 16, 1);   titleText("BLACKMORES JGONZA METR81 POMEZ666", 3, 17, 1);
    const u16 FIRE = BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START;
    while (JOY_readJoypad(JOY_1) & FIRE) frameEnd();
    bool on = TRUE; u8 t = 0;
#ifdef TEST_TITLEAUTO
    u16 af = 0;
#endif
    for (;;)                                                    // "PRESS FIRE TO PLAY" parpadea cada 25 fotogramas (50 Hz)
    {
        frameEnd();
        if (++t >= 25) { t = 0; on = !on; titlePress(on); }
        if (JOY_readJoypad(JOY_1) & FIRE) break;
#ifdef TEST_TITLEAUTO
        { if (++af == 150) break; }     // prueba: pulsa fuego solo a los ~2,5 s
#endif
    }
    fxPlay(FX_PRESS_FIRE);
    for (u8 k = 0; k < 25; k++)                                 // ~3 s de parpadeo rapido antes de empezar
    {
        for (u8 f = 0; f < 6; f++) { sfxUpdate(); frameEnd(); }
        on = !on; titlePress(on);
    }
    SYS_disableInts(); VDP_clearPlane(BG_A, TRUE); SYS_enableInts();
}

// ---------------- pantalla de carga e intro del original (disco: LOADERSP.SCR y DISC.BIN; tools/export_md_intro.py) ----------------
// La pantalla del CPC (40x25 celdas) va en las filas 1..25 del plano B con desplazamiento vertical de 4 px (centrada); el resto del plano es
// un tile liso con el color del borde (PAL1[1]). Indice de color = tinta del CPC; la tinta 0 sale del color de fondo (PAL0[0]).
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

static bool loaderScreen(void)                 // TRUE si se pulso un boton (salta tambien la intro)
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
    cpcPal(ld_pal);
    VDP_setEnable(TRUE);
    u16 prev = 0xFFFF;
    for (u16 f = 0; f < 250; f++)              // ~5 s (el original la muestra mientras carga el juego)
    {
        frameEnd();
        if (anyPress(&prev)) return TRUE;
    }
    return FALSE;
}

static void introPlay(void)                   // pelicula grabada de la intro: cambios de celdas y de paleta por fotograma + su musica
{
    frameEnd(); cpcBlack();
    VDP_setEnable(FALSE);
    VDP_loadTileData((const u32*) in_tiles, CPC_BASE, IN_NTILES, DMA);
    cpcPlane(IN_NTILES);
    VDP_setEnable(TRUE);
    songPlay(&song_intro);
    u16 prev = 0xFFFF, p = 0;
    for (u16 f = 0; f < IN_FRAMES; f++)
    {
        frameEnd();
        if (p < IN_NPALS && in_palf[p] == f) cpcPal(in_pals[p++]);
        for (u16 k = in_fev[f]; k < in_fev[f + 1]; k++)
        {
            u16 cell = in_ev[2 * k];
            VDP_setTileMapXY(BG_B, TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, CPC_BASE + in_ev[2 * k + 1]), cell % 40, 1 + cell / 40);
        }
        if (anyPress(&prev)) break;
    }
    soundStop();
}

static void cpcEnd(void)                      // deja el VDP como lo espera el juego
{
    frameEnd(); cpcBlack();
    VDP_clearPlane(BG_A, TRUE); VDP_clearPlane(BG_B, TRUE);
    VDP_setVerticalScroll(BG_B, 0); VDP_setVerticalScroll(BG_A, 0);
    VDP_setBackgroundColor(0);
}

int main(bool hardReset)
{
    VDP_setScreenWidth320();
    VDP_setHIntCounter(HUD_LINES - 1);
    SYS_setHIntCallback(hintCb);
    SYS_setVBlankCallback(vintCb);
    fmInit();
    hiLoad();
    VDP_setHInterrupt(TRUE);
    sHintRate = IS_PAL_SYSTEM ? 200 : 240;
    ntsc = !IS_PAL_SYSTEM;
    SPR_init();
    PSG_reset();

#if (!defined(TEST_SCREEN) && !defined(TEST_INPUT) && !defined(TEST_DIE) && !defined(TEST_DBG) && !defined(TEST_LONGSHOT) && !defined(TEST_TITLE) && !defined(TEST_LOADTIME)) || defined(TEST_INTRO)
    // al encender: pantalla de carga e intro del original (un boton en la pantalla de carga salta las dos; en la intro, la intro)
    if (!loaderScreen()) introPlay();
    cpcEnd();
#endif

    while (TRUE)        // titulo -> partida -> (game over / final) -> titulo
    {
#if !defined(TEST_SCREEN) && !defined(TEST_INPUT) && !defined(TEST_DIE) && !defined(TEST_DBG) && !defined(TEST_LONGSHOT) || defined(TEST_TITLE)
    titleScreen();
#endif
    resetGame();
    songPlay(&song_ingame);
    PAL_setPalette(PAL2, hero.palette->data, DMA);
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
    for (u8 k = 0; k < MAX_ENEMIES; k++) if (enemies[k].alive && enemies[k].type == EN_BOMBONA) killEnemy(&enemies[k]);     // prueba: destruye la bombona (abre la puerta)
  #endif
  #ifdef TEST_FEET
    for (u8 k = 0; k < MAX_ENEMIES; k++) if (enemies[k].alive && enemies[k].type == EN_PULPO) killEnemy(&enemies[k]);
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
#elif defined(TEST_WARPSEQ)
            if (f >= 10 && f < 14) j |= BUTTON_START;                                          // activa la depuracion (suelta START)
            if (f >= 20 && f < 26) j |= BUTTON_START | ((f < 22) ? BUTTON_RIGHT : 0);          // START + der: pantalla +1
            if (f >= 40 && f < 46) j |= BUTTON_START | ((f < 42) ? BUTTON_UP : 0);             // START + arriba: +10
            if (f >= 60 && f < 66) j |= BUTTON_START | ((f < 62) ? BUTTON_LEFT : 0);           // START + izq: -1
#elif defined(TEST_WALKR)
            if (f >= 30) j |= BUTTON_RIGHT;
#elif defined(TEST_PAUSE)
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
                if (startC) { dbgScreen = !dbgScreen; dbgDraw(); }            // START + C: numero de pantalla (depuracion)
                else if (!dead) { if (pauseMenu()) gameOver = TRUE; hudDirty = TRUE; }       // START: pausa
            }
            startUsed = FALSE; startC = FALSE;
        }
        prevStart = startNow; prevRaw = rawJ;
        if (dead || recoil) j = 0;
        bool left  = j & BUTTON_LEFT, right = j & BUTTON_RIGHT;
        static u16 prevJ = 0;
        if (!startNow && (j & BUTTON_C) && !(prevJ & BUTTON_C))     // boton C: modo invulnerable (para pruebas); con START pulsado es START + C (depuracion)
        {
            god = !god;
            godDraw();
            sfxPick();
        }
        prevJ = j;
        bool fireBtn = j & BUTTON_A;                  // A = disparo
        bool upBtn   = j & BUTTON_UP;
        bool jumpBtn = (j & BUTTON_B) || (upBtn && !fireBtn);   // B = salto (y arriba, como el original)   // original: disparo tiene prioridad sobre arriba (apuntar)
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
                    if (bossOn && !bossDying && curN == 41 && b->x + 4 >= 152 && b->x + 4 <= 168 && b->y + 4 >= 105 && b->y + 4 <= 120)   // cuadro centrado en el ojo (x 160); subido y recortado por abajo: la base queda justo bajo el punto amarillo
                    {
                        done = TRUE;
                        if (--bossHp == 0) bossDying = TRUE; else { bossFlashPal(TRUE); bossFlashT = 4; fxPlay(FX_IMP_ART_CERRADO); }      // EFECTO_FLASH + FX_imp_art_cerrado
                        break;
                    }
                    for (u8 k = 0; k < MAX_ENEMIES; k++)
                    {
                        Enemy* e = &enemies[k];
                        if (hitEnemy(e, b->x + 4, b->y + 4))
                        {
                            done = TRUE;
                            if (enemyHit(e)) hudDirty = TRUE;
                            break;
                        }
                    }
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
                    taken |= bit;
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
                    else { showText(TEXTOS[txt]); suppressed |= bit; hudDirty = TRUE; }   // sin cumplirse: texto, hasta recargar la pantalla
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
                    if (!(taken & (1UL << 8))) { showText(TEXTOS[4]); hudDirty = TRUE; }
                }
                else if (st->kind == 10)                                        // jefe: textos 5 y 6 y lanzamiento de las torretas
                {
                    taken |= bit; showText(TEXTO_5); showText(TEXTO_6); hudDirty = TRUE;
                    bossStart();
                }
                else if (st->kind == 6)                                         // zona de texto (una sola vez)
                {
                    taken |= bit; showText(TEXTOS[st->aux]); hudDirty = TRUE;
                }
            }

        // --- enemigos (patrulla) y contacto con el heroe ---
        if (invuln) invuln--;
        bool hurt = deadTouch;
        for (u8 k = 0; k < MAX_ENEMIES; k++)
        {
            Enemy* e = &enemies[k];
            if (e->alive)
            {
                if (e->fl && --e->fl == 0) enFlash(e, FALSE);                 // fin del destello
                // El original mueve 4 px cada (cad+1) pasos de 2 frames: 2/(cad+1) px por frame. 'stepTick' = un paso del sprite (cad+1 pasos)
                bool stepTick = FALSE;
                if (++e->tm >= (e->cad + (e->type == EN_BABOSA ? 2 : 1)) * 2) { e->tm = 0; stepTick = TRUE; }
                if (e->type == EN_BABOSA)
                {
                    // la babosa avanza a saltos de 4 px como el original (6 y 8 se veian artificiales) con cada cambio de fotograma de su animacion, no a 1 px suave:
                    // un salto cada (cad+2)*2 fotogramas (algo mas lenta que el original, a peticion)
                    if (stepTick)
                        for (u8 q = 0; q < 4; q++)
                        {
                            s16 nx = e->x + e->dir;
                            s16 edge = (e->dir > 0) ? nx + e->w : nx - 1;
                            if (nx < e->min || nx > e->max || solidCol(edge, e->y, e->y + e->h - 1)) { e->dir = -e->dir; break; }
                            e->x = nx;
                        }
                }
                else if (e->type <= EN_ALMEJA_D || (e->type == EN_PULPO && e->ph == 0))
                {
                    e->acc += 512 / (e->cad + 1);
                    while (e->acc >= 256)
                    {
                        e->acc -= 256;
                        if (e->vert)
                        {
                            s16 ny = e->y + e->dir;
                            if (ny < e->min || ny > e->max) e->dir = -e->dir; else e->y = ny;
                        }
                        else
                        {
                            s16 nx = e->x + e->dir;
                            s16 edge = (e->dir > 0) ? nx + e->w : nx - 1;
                            if (nx < e->min || nx > e->max || (e->type <= EN_RANA && solidCol(edge, e->y, e->y + e->h - 1))) e->dir = -e->dir;
                            else e->x = nx;
                        }
                    }
                }
                if (e->type == EN_BABOSA)
                {
                    if (stepTick) { e->t ^= 1; enFrame(e, e->t); }
                    SPR_setHFlip(e->spr, e->dir < 0);
                }
                else if (e->type == EN_RANA)
                {
                    static const u8 RANA_SEQ[4] = { 0, 1, 0, 2 };           // DSPR_RANA_CORRER
                    if (stepTick)
                    {
                        e->t = (e->t + 1) & 3; enFrame(e, RANA_SEQ[e->t]);
                        if (e->cd) e->cd--;
                        if (!e->cd) { e->dir = -e->dir; e->cd = (e->dir > 0) ? rndRange(0, 100) : rndRange(25, 125); }   // giro al azar (CHECK_NIVEL)
                    }
                }
                else if (e->type == EN_DISPARADOR)
                {
                    static const u8 DISP_SEQ[8] = { 0, 0, 1, 1, 2, 2, 3, 3 };       // DSPR_DISPARADOR
                    if ((tick & 1) == 0)                                            // un paso del original = 2 frames
                    {
                        e->t = (e->t + 1) & 7; enFrame(e, DISP_SEQ[e->t]);
                        if (e->cd) e->cd--;
                        if (!e->cd)
                        {
                            EBullet* eb = ebNew(e->dir > 0 ? e->x + 20 : e->x - 8, e->y + 2);
                            if (eb) { eb->vx = (s32)e->dir * 2 * 256; e->cd = e->cad; fxPlay(FX_DISP_ARTEFACTO); }      // recta horizontal (2 px/frame; antes 3, demasiado rapido en consola)
                            else e->cd = 1;                                                    // sin hueco libre: reintenta el paso siguiente
                        }
                    }
                    SPR_setHFlip(e->spr, e->dir < 0);
                }
                else if (e->type == EN_RANAS)
                {
                    static const u8 FARR[29] = { 96,88,80,72,64,56,48,40,32,24,16,0,0,0,0,0,0,0,16,24,32,40,48,56,64,72,80,88,96 };
                    static const s8 FDY[29]  = { -8,-8,-8,-8,-8,-8,-8,-8,-8,-8,-8,-4,-3,-1,0,0,1,3,4,8,8,8,8,8,8,8,8,8,8 };
                    static const u8 LFR[10]  = { 3,1,2,2,3,3,1,1,2,2 };               // DSPR_RANA_ATERRIZA
                    static const s8 LDY[10]  = { 8,-1,-1,0,1,1,0,0,0,0 };             // offset_rana_ATE
                    static const u8 RANA_SEQ[4] = { 0, 1, 0, 2 };
                    if (e->ph == 0)
                    {
                        if ((tick & 3) == 0)
                        {
                            e->t = (e->t + 1) & 3; enFrame(e, RANA_SEQ[e->t]);
                            if (e->cd) e->cd--;
                            if (!e->cd) { e->cd = e->cad; e->ph = 1; }
                        }
                    }
                    else if (e->ph == 1)
                    {
                        if ((tick & 1) == 0)
                        {
                            u8 i = e->ji;
                            e->y += FDY[i]; enFrame(e, i < 13 ? 2 : 3);
                            i++;
                            if (i >= 29 || FARR[i] > e->acc) { e->ph = 2; e->step = 0; } else e->ji = i;
                        }
                    }
                    else if ((tick & 3) == 0)
                    {
                        e->y += LDY[e->step]; enFrame(e, LFR[e->step]);
                        if (++e->step >= 10)
                        {
                            e->ph = 0; e->t = 0; enFrame(e, 0);
                            e->ji = 0; for (u8 q = 0; q < 29; q++) if (FARR[q] == e->acc) { e->ji = q; break; }
                        }
                    }
                }
                else if (e->type == EN_PULPO)
                {
                    if (e->ph == 0 && stepTick) enFrame(e, (e->frm + 1) % 6);          // la cabeza anima al andar
                    if ((tick & 1) == 0)                                                // un paso del original = 2 frames
                    {
                        e->step = (e->step + 1) % 6; SPR_setFrame(e->ft, e->step);      // los pies animan a 25 fps (ICAD=0)
                        if (e->t)                                                       // variante que dispara
                        {
                            if (e->ph == 0) { if (e->cd) e->cd--; else { e->ph = 1; e->cd = 50; } }     // anda 100..150 pasos, luego se para 50
                            else if (!e->cd) { e->ph = 0; e->cd = rndRange(100, 150); }
                            else
                            {
                                if (e->cd == 25 && (e->dir > 0 ? e->x / 4 < 0x48 : e->x / 4 >= 3))     // limites de inicia_disparo_Malo
                                    { if (ebAimed((x + 12 < e->x) ? e->x - 8 : e->x + 20, e->y + 8, x, y)) fxPlay(FX_DISP_BIOLOGICO); }
                                e->cd--;
                            }
                        }
                    }
                }
                else if (e->type == EN_PLANTA)
                {
                    static const u8 PSEQ[30] = { 0,1,2,3,3, 2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2, 3,3,2,1,0 };      // DSPR_PLANTA_ABRE (30 pasos)
                    if ((tick & 1) == 0)
                    {
                        if (e->ph == 0)
                        {
                            if (e->cd) e->cd--;
                            if (!e->cd) { e->ph = 1; e->step = 0; enFrame(e, PSEQ[0]); }
                        }
                        else
                        {
                            e->step++;
                            if (e->step == 14)
                            {
                                if (ebFree() >= 2)
                                {
                                    EBullet* r = ebNew(e->x, e->y - 6);     if (r) { r->kind = 1; r->sgn = 1; fxPlay(FX_DISP_BIOLOGICO); }
                                    EBullet* l = ebNew(e->x + 8, e->y - 6); if (l) { l->kind = 1; l->sgn = -1; }
                                }
                                else e->step = 13;                                  // sin balas libres: espera (SPR_A=13 del original)
                            }
                            if (e->step >= 30) { e->ph = 0; e->cd = rndRange(0, 75) + e->cad; enFrame(e, 0); }
                            else enFrame(e, PSEQ[e->step]);
                        }
                    }
                }
                else if (e->type == EN_TORRETA)
                {
                    static const u8 TSEQ[53] = { 0,1,1,1,1,2,2,2,0,0,0, 1,1,1,2,2,2,0,1,2, 0,1,2,0,1,2,0,1,2, 0,1,2,0,1,2,0,0,1,1, 2,2,2,0,0,0,1,1,1,1, 2,2,2,2 };   // DSPR_TORRETA_GIRA
                    if ((tick & 1) == 0)
                    {
                        if (e->ph == 0)
                        {
                            if (e->cd) e->cd--;
                            if (!e->cd) { e->ph = 1; e->step = 0; enFrame(e, TSEQ[0]); }
                        }
                        else
                        {
                            e->step++;
                            if (e->step == 25 && ebAimed(e->x + 4, e->y + 16, x, y)) fxPlay(FX_DISP_ARTEFACTO);
                            if (e->step >= 52) { e->ph = 0; e->cd = rndRange(0, 50) + e->cad; enFrame(e, 0); }
                            else enFrame(e, TSEQ[e->step]);
                        }
                    }
                }
                else
                {
                    static const u8 ABRIR[21]  = { 3,2,2,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 };   // DSPR_ALMEJA_ABRIR
                    static const u8 CERRAR[21] = { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,2,2,3,3 };   // DSPR_ALMEJA_CERRAR
                    if (e->type == EN_ALMEJA)
                    {
                        if (e->ph == 0)
                        {
                            if ((tick & 1) == 0 && e->cd) e->cd--;
                            if (!e->cd) { e->ph = 1; e->step = 0; enFrame(e, ABRIR[0]); }
                        }
                        else
                        {
                            if (e->ph == 2 && e->step == 0 && e->t == 0)          // el disparo sale al empezar a cerrarse
                            {
                                if (ebAimed((x + 12 < e->x) ? e->x - 8 : e->x + 20, e->y + 8, x, y)) { e->t = 1; fxPlay(FX_DISP_BIOLOGICO); }
                            }
                            if (stepTick)
                            {
                                if (e->step >= 20)
                                {
                                    if (e->ph == 1) { e->ph = 2; e->step = 0; e->t = 0; enFrame(e, CERRAR[0]); }
                                    else { e->ph = 0; e->t = 0; e->cd = rndRange(125, 200); enFrame(e, 3); }
                                }
                                else { e->step++; enFrame(e, e->ph == 1 ? ABRIR[e->step] : CERRAR[e->step]); }
                            }
                        }
                    }
                }
                SPR_setPosition(e->spr, e->x, e->y);
                if (e->ft) SPR_setPosition(e->ft, e->x, e->y + 16);
                // contacto
                if (e->type != EN_BOMBONA && !invuln && !dead && x + HB_R >= e->x && x + HB_L <= e->x + e->w && y + HB_H > e->y && y + (crouch ? 8 : 0) < e->y + e->h) hurt = TRUE;
            }
            else if (e->ex)
            {
                if (e->type == EN_BOMBONA && e->exT == 16)                // al llegar la explosion al frame 3 se abre la puerta (Explosion_malo_y_puerta)
                    for (u8 s = 0; s < cur->nSt; s++)
                        if (cur->st[s].kind == 5 && cur->st[s].id == 8 && !(taken & (1UL << 8))) openDoor(&cur->st[s]);
                if (--e->exT == 0) { SPR_releaseSprite(e->ex); e->ex = NULL; }
                else SPR_setFrame(e->ex, EXSEQ[(28 - e->exT) / 4]);
            }
        }
        // balas enemigas (linea recta hacia donde estaba el heroe al disparar)
        for (u8 j = 0; j < MAX_EBULLETS; j++)
        {
            EBullet* eb = &ebullets[j];
            if (!eb->on) continue;
            bool gone;
            if (eb->kind == 1)                                   // parabola de la planta (PATH_PARABOLA): un paso cada 2 frames, sin chocar con el escenario
            {
                static const s8 PDY[26] = { -4,-4,-3,-3,-2,-1,0,1,2,3,3,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4 };
                static const u8 PDX[26] = { 1,1,1,1,1,1,1,1,1,1,1,1,0,1,0,0,1,0,0,0,1,0,0,0,0,1 };
                if ((tick & 1) == 0)
                {
                    if (eb->pi < 26) { eb->x += PDX[eb->pi] * 4 * eb->sgn; eb->y += PDY[eb->pi]; eb->pi++; }
                    else eb->y += 4;
                }
                gone = eb->x < -8 || eb->x > 320 || eb->y < PLAY_TOP || eb->y >= PLAY_BOTTOM - 8;
            }
            else
            {
                eb->fx += eb->vx; eb->fy += eb->vy; eb->x = eb->fx >> 8; eb->y = eb->fy >> 8;
                gone = eb->x < -8 || eb->x > 320 || eb->y + 4 < PLAY_TOP || eb->y > PLAY_BOTTOM || solidAt(eb->x + 4, eb->y + 4);
            }
            if (!gone && !invuln && !dead && eb->x + 4 >= x + HB_L && eb->x + 4 <= x + HB_R && eb->y + 4 >= y + (crouch ? 8 : 0) && eb->y + 4 <= y + HB_H) { hurt = TRUE; gone = TRUE; }
            if (gone) { SPR_releaseSprite(eb->spr); eb->on = FALSE; }
            else SPR_setPosition(eb->spr, eb->x, eb->y);
        }
        if (hurt && !invuln && !dead && !god)
        {
            invuln = INVULN_FRAMES;
            if (hp) hp--;
            fxPlay(FX_IMP_ENEM_PROTA);
            hudDirty = TRUE;
            if (hp == 0 && !dead)
            {
                dead = TRUE; deadT = 0;
                SPR_setVisibility(spr, HIDDEN);
                // original (explota_al_morir): el heroe se sustituye por la explosion grande (x+4, y+4)
                heroEx = SPR_addSprite(&explo2, x + 4, y + 4, TILE_ATTR(sprPal, TRUE, FALSE, FALSE)); fxPlay(FX_EXP_HEROE); fxPlay(FX_EXP_GRANDE);      // explosion del heroe: capa grave larga + la grande
                SPR_setAutoAnimation(heroEx, FALSE);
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
            if (deadT < 150) VDP_setHorizontalScroll(BG_B, (deadT & 1) ? 4 : 0);        // temblor del fondo (150 pasos del original)
            else if (deadT == 150)
            {
                VDP_setHorizontalScroll(BG_B, 0);
                for (u8 g = 0; g < 9; g++) hudPut(hud_gameover[g], 16 + g, 14);
            }
            else if (deadT >= 400) gameOver = TRUE;                                     // 150 + 250 pasos (original)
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
#ifdef TEST_BOSSHIT
        { static u16 tf = 0; if (++tf % 90 == 0) { bossFlashPal(TRUE); bossFlashT = 4; } }       // prueba del destello del jefe
#endif
        if (bossFlashT && --bossFlashT == 0) bossFlashPal(FALSE);
        if (bossDying) bossEnding(spr, hp);
        if (gameOver) break;
        if (shakeT && !dead)                                                    // temblor corto al destruir un enemigo grande
        {
            shakeT--;
            VDP_setHorizontalScroll(BG_B, shakeT ? ((shakeT & 1) ? 3 : -3) : 0);
        }
        sfxUpdate();
        lightUpdate();
        SPR_update();
        frameEnd();
        if (gameOver) break;
    }
    hiSave();
    }       // fin del bucle titulo/partida
    return 0;
}
