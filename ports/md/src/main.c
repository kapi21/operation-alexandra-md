#include <genesis.h>
#include "resources.h"
#include "hud_data.h"
#include "world_data.h"
#include "light_data.h"
#include "title_data.h"
#include "sound.h"
#include "intro.h"
#include "game.h"
#include "lang_data.h"
#include "map_data.h"
#define GAME_VERSION "0.9"          // tambien en la cabecera (src/boot/rom_head.c) y en release/README.txt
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

// ---------------- opciones (menu del titulo; se guardan en la SRAM) ----------------
typedef struct { u8 lang, music, sfx, diff, swap, upjump, md; } Options;    // diff: 0 facil, 1 normal (el original), 2 dificil; swap: B dispara y A salta;
                                                                         // md: MODO MD (fundidos, penumbra con sombra del VDP, copos de nieve)
static Options opt = { LANG_EN, 7, 7, 1, 0, 1, 0 };
#if defined(TEST_SCREEN) || defined(TEST_INPUT) || defined(TEST_DBG)
static bool devMode = TRUE;       // los builds de prueba usan las teclas de depuracion
#else
static bool devMode = FALSE;      // modo desarrollador: arriba arriba abajo abajo izq der izq der B A en el titulo
#endif
#define TX(id) texts[opt.lang][id]
#define TEXTO(n) (T_TEXTO1 + ((n) - 1) * 3)          // TEXTO_n del original: 3 lineas
static const u8 INVULN_BY_DIFF[3] = { 120, 60, 40 };   // pasos de invulnerabilidad tras una herida (normal = INTERVALO_INVULNERABLE)
static const s16 EBSPEED_BY_DIFF[3] = { 384, 512, 768 };   // velocidad de las balas enemigas (1/256 px por fotograma): 1,5 / 2 / 3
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
    e->exT = e->ex ? 28 : 0;          // 7 pasos (frames 0,0,1,2,3,4,5) x 4 ticks; sin sprite libre no hay explosion
}
static const u8 EXSEQ[7] = { 0, 0, 1, 2, 3, 4, 5 };

// ---------------- HUD (original: tileset1 + supertiles hud_*, plano A, PAL3) ----------------
#define HP_MAX        10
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
    VDP_setTileMapXY(BG_A, TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, HUD_TILE_BASE + tile), x, y);      // prioridad: no le afecta la sombra del MODO MD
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

// nombres antiguos (se usan en muchos sitios): ahora disparan los efectos del original
static void sfxBoom(void) { fxPlay(FX_EXP_GRANDE); }
static void sfxShot(void) { fxPlay(longShot ? FX_DISPARO_PROTA_L : FX_DISPARO_PROTA); }
static void sfxPick(void) { fxPlay(FX_COGER_OBJETO); }

// ---------------- pantallas ----------------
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
static void flakesStop(void)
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
static void flakesStart(void)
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
static void flakesUpdate(void)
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

static void clearActors(void)
{
    flakesStop();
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
        eb->spr = SPR_addSprite(&bala, sx, sy, TILE_ATTR(sprPal, TRUE, FALSE, FALSE));
        if (!eb->spr) return NULL;                                  // sin sprites libres: no dispara
        eb->on = TRUE; eb->kind = 0; eb->pi = 0; eb->sgn = 1; eb->x = sx; eb->y = sy; eb->fx = (s32)sx << 8; eb->fy = (s32)sy << 8; eb->vx = eb->vy = 0;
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
    eb->vx = dx * EBSPEED_BY_DIFF[opt.diff] / dist; eb->vy = dy * EBSPEED_BY_DIFF[opt.diff] / dist;      // dificultad: velocidad de las balas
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

static bool shOn = FALSE;
static bool mapOn = FALSE;          // mapa de la pausa a la vista: frameEnd no toca la paleta (nieve, rayo, luz)
static bool faded = FALSE, fadeBusy = FALSE;     // MODO MD: pantalla fundida a negro / fundido en marcha (los efectos de paleta esperan)
static void shadowSet(bool on) { if (on != shOn) { VDP_setHilightShadow(on); shOn = on; } }
void frameEnd(void)
{
    SYS_doVBlankProcess();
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
static void fadeOut(void)
{
    if (!opt.md || faded) return;
    frameEnd();                                    // que se apliquen los cambios de paleta pendientes
    fadeBusy = TRUE;
    u16 src[64]; PAL_getColors(0, src, 64);
    for (s8 k = 7; k >= 0; k--) { frameEnd(); frameEnd(); fadeWrite(src, k); }
    VDP_setEnable(FALSE);
    frameEnd();
    // con la pantalla ya apagada se devuelve la paleta: si la pantalla siguiente no carga otra (p. ej. del titulo a las opciones,
    // que comparten fondo), fadeIn sube desde negro hasta esta y no se queda en negro
    PAL_setColors(0, src, 64, CPU);
    faded = TRUE; fadeBusy = FALSE;
}
static void fadeIn(void)
{
    if (!faded) return;
    u16 src[64]; PAL_getColors(0, src, 64);
    fadeWrite(src, 0);
    VDP_setEnable(TRUE);
    faded = FALSE; fadeBusy = TRUE;
    for (u8 k = 1; k <= 8; k++) { frameEnd(); frameEnd(); fadeWrite(src, k); }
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
        else         { e->min = e->x; e->max = e->x + d->range; }
        e->dir = (e->type == EN_DISPARADOR) ? d->dir : 1; e->hp = ENEMY_HP; e->t = 0; e->ex = NULL; e->ph = 0; e->step = 0;
        // los que miran a la izquierda (tipos _IZQ) empiezan al final de su recorrido y van hacia la izquierda (Coge_Supersprites:
        // DESP = IDESP y X = X + IDESP); los demas, al principio y hacia la derecha / abajo
        if (d->dir < 0 && !e->vert && e->type != EN_DISPARADOR && e->type != EN_RANAS) { e->x = e->max; e->dir = -1; }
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
        if (!e->spr) { e->alive = FALSE; return; }
        SPR_setAutoAnimation(e->spr, FALSE);
        if (e->type == EN_PULPO)
        {
            e->ft = SPR_addSprite(&pulpo_aba, e->x, e->y + 16, TILE_ATTR(sprPal, TRUE, FALSE, FALSE));
            if (e->ft) SPR_setAutoAnimation(e->ft, FALSE);
        }
        enFrame(e, (e->type == EN_ALMEJA || e->type == EN_ALMEJA_D) ? 3 : 0);
}

// mapa de la pausa: pantallas visitadas en esta partida (bit n)
static u8 visited[(NUM_SCREENS + 7) / 8];
static void mapVisit(u8 n) { visited[n >> 3] |= 1 << (n & 7); }
static bool mapSeen(u8 n) { return visited[n >> 3] & (1 << (n & 7)); }

static void loadScreen(u8 n)
{
    clearActors();
    SPR_update();
    sprPal = IS_LIGHT_SCREEN(n) ? PAL1 : PAL2;
    if (gHeroSpr) SPR_setPalette(gHeroSpr, sprPal);
    VDP_setEnable(FALSE);
    cur = &screens[n]; curN = n; suppressed = 0;
    mapVisit(n);
    PAL_setPalette(PAL0, cur->pal[0], CPU);
    PAL_setPalette(PAL1, cur->pal[1], CPU);
    // tiles por DMA desde la ROM (datos const: la DMA lee directamente de ahi) y el mapa fila a fila con autoincremento
    // (antes 1120 VDP_setTileMapXY sueltos: ~5,5 fotogramas por pantalla)
    VDP_loadTileData((const u32*) cur->tiles, BG_TILE_BASE, cur->ntiles, DMA);
    VDP_setTileMapDataRectEx(BG_B, cur->map, BG_TILE_BASE, 0, 0, 40, 28, 40, CPU);
    if (n != 0 && n != 50) VDP_clearTileMapRect(BG_B, 0, 0, 40, 6);     // bajo el HUD: las 4 primeras filas del escenario las tapa el HUD en el original; aqui se verian por sus pixeles transparentes
    for (u8 i = 0; i < cur->nSt; i++)
        if (taken & (1UL << cur->st[i].id)) restoreStatic(&cur->st[i]);
    for (u8 i = 0; i < cur->nEn && i < MAX_ENEMIES; i++) spawnEnemy(i);
    initLight(n);
    bool shadowLight = opt.md && IS_LIGHT_SCREEN(n);          // MODO MD: penumbra con el modo sombra del VDP en vez de la paleta oscura
    PAL_setPalette(PAL0, (palDark && !shadowLight) ? darkPal[0] : normPal[0], CPU); PAL_setPalette(PAL1, (palDark && !shadowLight) ? darkPal[1] : normPal[1], CPU); PAL_setPalette(PAL2, normPal[2], CPU); palPending = FALSE;   // pantalla apagada: se puede escribir ya
    shadowSet(shadowLight && palDark);
    snowOn = (n == 1 || n == 2 || n == 3 || n == 4 || n == 5 || n == 6 || n == 17 || n == 26); snowStep = 0; snowT = 0;
    beamOn = cur->beam; beamT = 0; beamYel = FALSE;      // la paleta exportada ya trae el naranja en el indice 15
    if (dbgScreen) dbgDraw();
    if (opt.md && snowOn)                                     // MODO MD: el cielo quieto (sin los copos de tinta del original) y nieve de sprites
    {
        static u16 calm[16];
        for (u8 k = 0; k < 16; k++) calm[k] = (k >= 2 && k <= 13) ? 0 : normPal[1][k];
        normPal[1] = calm;
        PAL_setPalette(PAL1, calm, CPU);
        flakesStart();
    }
    VDP_setEnable(!faded);                                    // tras un fundido la pantalla se enciende en fadeIn()
}

// ---------------- textos del protagonista (original: Pinta_HUD_Texto + Espera_HUD_Tecla) ----------------
// El texto sustituye la zona central del HUD (cols 5..38) por el panel de relleno, escribe 3 lineas letra a letra
// (2 frames por letra, 25 tras . : , ! ?) con un chasquido por letra, y espera a que se pulse una tecla (triangulo parpadeante).
static void waitFrames(u8 n) { while (n--) frameEnd(); }

static void hudPanel(bool fill)         // fill: panel liso de texto; si no, restaura los marcos originales (cols 5..38)
{
    for (u8 r = 0; r < HUD_ROWS; r++)
        for (u8 c = 5; c <= 38; c++)
            hudPut(hud_map[r * HUD_COLS + (fill ? 2 : c)], c, r + 1);
    if (!fill) { if (dbgScreen) dbgDraw(); if (god) godDraw(); }     // el marco original las borra: volver a pintar las marcas de depuracion
}

static void showText(u16 id)               // id = TEXTO(n): 3 lineas del idioma elegido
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
                VDP_setTileMapXY(BG_B, (e & 0xE000) | (BG_TILE_BASE + (e & 0x1FFF)), d->col + c, d->row + r);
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
        for (u8 f = 0; f < 40; f++) { SPR_update(); frameEnd(); }
    }
}

static void bossShake(u16 f) { VDP_setHorizontalScroll(BG_B, (f & 1) ? 4 : 0); }

static void endText(const char* s, u8 col, u8 row)          // Imprime_Texto del final (fuente roja)
{
    for (u8 i = 0; s[i]; i++) if (s[i] != ' ') hudPut(hud_font[s[i] - 32], col + i, row);
}

static Sprite *gPortrait = NULL;
static bool gameOver = FALSE;      // la partida ha terminado (muerte o final): el bucle principal vuelve al titulo

static void castShow(void);
static void creditsRoll(void);
static void endScreen(void)                // pantalla 50 + textos finales, sin HUD; con una tecla reinicia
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
    castShow();                            // presentacion de personajes
    creditsRoll();                         // creditos finales (rodillo)
    fadeOut();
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
                    if (ex_t[k] == 0) { SPR_setVisibility(ex[k], VISIBLE); sfxBoom(); }
                    u8 step = ex_t[k] / 4;
                    if (step >= 7)                                   // nueva_posicion_ee
                    {
                        SPR_setPosition(ex[k], XR[k][0] + random() % (XR[k][1] - XR[k][0]), 48 + random() % 144);
                        ex_t[k] = 0; step = 0; sfxBoom();
                    }
                    SPR_setFrame(ex[k], EXSEQ[step]);
                }
            SPR_update(); frameEnd();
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
// opciones: 'OPT2' + 7 bytes + suma, a partir del byte 12
#define OPT_MAGIC 0x4F505432UL
static void optLoad(void)
{
    SRAM_enableRO();
    if (SRAM_readLong(12) == OPT_MAGIC)
    {
        u8 b[7], sum = 0;
        for (u8 k = 0; k < 7; k++) { b[k] = SRAM_readByte(16 + k); sum += b[k]; }
        if (sum == SRAM_readByte(23) && b[0] < NUM_LANGS && b[1] <= 7 && b[2] <= 7 && b[3] <= 2 && b[4] <= 1 && b[5] <= 1 && b[6] <= 1)
        { opt.lang = b[0]; opt.music = b[1]; opt.sfx = b[2]; opt.diff = b[3]; opt.swap = b[4]; opt.upjump = b[5]; opt.md = b[6]; }
    }
    SRAM_disable();
    soundVolume(opt.music, opt.sfx);
}
static void optSave(void)
{
    u8 b[7] = { opt.lang, opt.music, opt.sfx, opt.diff, opt.swap, opt.upjump, opt.md }, sum = 0;
    SRAM_enable();
    SRAM_writeLong(12, OPT_MAGIC);
    for (u8 k = 0; k < 7; k++) { SRAM_writeByte(16 + k, b[k]); sum += b[k]; }
    SRAM_writeByte(23, sum);
    SRAM_disable();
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
static void pauseWord(const char* s, const u16* font, u8 col, u8 row)     // font: hud_font_pur, hud_font_r1 o hud_font (rojo2)
{
    for (u8 i = 0; s[i]; i++) hudPut(font[s[i] - 32], col + i, row);
}
static void pauseDraw(u8 sel, bool full)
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
static void pauseClose(void)              // vuelve el HUD de juego (Pinta_HUD_Juego)
{
    for (u8 r = 0; r < HUD_ROWS; r++)
        for (u8 c = 0; c < HUD_COLS; c++) hudPut(hud_map[r * HUD_COLS + c], c, r + 1);
    if (gPortrait) SPR_setVisibility(gPortrait, VISIBLE);
    if (dbgScreen) dbgDraw();
    if (god) godDraw();
}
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
static void mapShow(void)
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

static bool pauseMenu(void)         // TRUE = salir al titulo
{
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
    return sel == 1;
}

// estado de una partida nueva (el original lo inicializa al pulsar fuego en el menu; la puntuacion maxima se conserva)
static void resetGame(void)
{
    taken = 0; suppressed = 0; carried = 0xFF;
    memset(visited, 0, sizeof(visited));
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
#define C_GREEN  0
#define C_PURPLE 1
#define C_RED1   2
#define C_RED2   3

// fondo del titulo (pantalla 0) y su fuente
static void titleGfx(void)
{
    clearActors(); SPR_update();
    SPR_reset(); gHeroSpr = NULL; gPortrait = NULL;
    loadScreen(0);
    VDP_clearPlane(BG_A, TRUE);
    PAL_setPalette(PAL2, title_pal, CPU);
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
static void waitRelease(void) { while (JOY_readJoypad(JOY_1) & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_START)) frameEnd(); }

// ---------------- creditos (opcion del titulo y tras la pantalla final) ----------------
static void creditsScreen(bool ending)
{
    if (ending) soundStop();
    titleGfx();
    if (ending) songPlay(&song_menu);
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
static void castShow(void)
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
    RL_S("COPYRIGHT 2018 4MHZ", C_PURPLE), RL_GAP, RL_GAP, RL_GAP,
    RL_T(T_C_MD, C_GREEN), RL_S("KAPITOSTES 2026", C_RED2),
    RL_GAP, RL_GAP, RL_GAP, RL_GAP, RL_GAP, RL_GAP, RL_GAP, RL_GAP,       // 15 lineas en blanco: cuando el agradecimiento llega al centro,
    RL_GAP, RL_GAP, RL_GAP, RL_GAP, RL_GAP, RL_GAP, RL_GAP,               // todo lo anterior ya ha salido por arriba
    RL_T(T_C_THANKS, C_RED2),
};
#define ROLL_N (sizeof(ROLL) / sizeof(ROLL[0]))
static void creditsRoll(void)              // va tras castShow: la musica del menu ya suena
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
enum { OP_LANG, OP_MUSIC, OP_SFX, OP_DIFF, OP_BUTTONS, OP_UPJUMP, OP_MD, OP_TEST, OP_INTRO, OP_CLEAR, OP_BACK, OP_COUNT };
#define OPT_ROW0 9           // 11 lineas: filas 9..19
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
    static const u16 LABEL[OP_COUNT] = { T_O_LANGUAGE, T_O_MUSIC, T_O_SFX, T_O_DIFFICULTY, T_O_BUTTONS, T_O_UPJUMP, T_O_MDMODE, T_O_SOUNDTEST, T_O_INTRO, T_O_CLEAR, T_O_BACK };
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
            titleGfx(); songPlay(&song_menu); songChanged = FALSE; musicOn = TRUE;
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
static const u16 MENU_ITEMS[3] = { T_M_START, T_M_OPTIONS, T_M_CREDITS };
static u8 menuCol(void)
{
    u8 w = 0;
    for (u8 i = 0; i < 3; i++) if (strlen(TX(MENU_ITEMS[i])) > w) w = strlen(TX(MENU_ITEMS[i]));
    return (40 - w) / 2 + 1;
}
static void titleDraw(u8 sel)
{
    for (u8 r = 6; r < 28; r++) titleRow(r);
    titleText(TX(T_BEST), 22 - strlen(TX(T_BEST)), 7, C_GREEN);  titleNumber(hiScore, 23, 7, C_GREEN);
    titleText(TX(T_LAST), 22 - strlen(TX(T_LAST)), 8, C_RED1);   titleNumber(score, 23, 8, C_RED1);
    for (u8 i = 0; i < 3; i++) menuItem(TX(MENU_ITEMS[i]), menuCol(), 11 + 2 * i, i == sel);
    titleCenter("MD VERSION KAPITOSTES 2026 V" GAME_VERSION, 19, C_RED2);
    titleText("COPYRIGHT 2018", 10, 21, C_PURPLE);
    if (devMode) titleCenter(TX(T_DEVMODE), 24, C_GREEN);
}
static void titleScreen(void)
{
    static const u16 CODE[10] = { BUTTON_UP, BUTTON_UP, BUTTON_DOWN, BUTTON_DOWN, BUTTON_LEFT, BUTTON_RIGHT, BUTTON_LEFT, BUTTON_RIGHT, BUTTON_B, BUTTON_A };
    soundStop(); titleGfx(); songPlay(&song_menu);
    u8 sel = 0, code = 0; u16 prev = 0xFFFF, idle = 0;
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
        if (sel != old) { fxPlay(FX_MENU_OPCION); titleDraw(sel); continue; }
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

int main(bool hardReset)
{
    VDP_setScreenWidth320();
    soundInit();
    hiLoad();
    optLoad();
#ifdef TEST_LANG
    opt.lang = TEST_LANG;
#endif
#ifdef TEST_MD
    opt.md = 1;                 // prueba: MODO MD activado
#endif
    ntsc = !IS_PAL_SYSTEM;
    SPR_init();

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
    SPR_update(); fadeIn();                  // MODO MD: la partida aparece con un fundido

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
        bool hurt = deadTouch;
        s8 shotDir = 0;                      // direccion en x de la bala enemiga que le ha dado (0 = no ha sido una bala)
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
                            // el pulpo cambia de sentido si el paso siguiente choca con el heroe (colision_SPRITE0 en Update_Pulpo_Px)
                            bool heroHit = e->type == EN_PULPO && !dead && nx + e->w - 1 >= x + HB_L && nx <= x + HB_R && e->y + e->h > y && e->y < y + HB_H;
                            if (nx < e->min || nx > e->max || heroHit || (e->type <= EN_RANA && solidCol(edge, e->y, e->y + e->h - 1))) e->dir = -e->dir;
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
                            if (eb) { eb->vx = (s32)e->dir * EBSPEED_BY_DIFF[opt.diff]; e->cd = e->cad; fxPlay(FX_DISP_ARTEFACTO); }      // recta horizontal (2 px/frame; antes 3, demasiado rapido en consola)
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
                    static const u8 PSEQ[30] = { 0,1,2,3,3, 2,2,2,2,2,2,2,2,2,2, 2,2,2,2,2,2,2,2,2,2, 3,3,2,1,0 };      // DSPR_PLANTA_ABRE de H Data.asm: 5 + 20 + 5 pasos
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
            if (!gone && !invuln && !dead && eb->x + 4 >= x + HB_L && eb->x + 4 <= x + HB_R && eb->y + 4 >= y + (crouch ? 8 : 0) && eb->y + 4 <= y + HB_H) { hurt = TRUE; gone = TRUE; shotDir = (eb->kind == 1) ? eb->sgn : (eb->vx > 0 ? 1 : eb->vx < 0 ? -1 : 0); if (!shotDir) shotDir = flip ? -1 : 1; }
            if (gone) { SPR_releaseSprite(eb->spr); eb->on = FALSE; }
            else SPR_setPosition(eb->spr, eb->x, eb->y);
        }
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
                dead = TRUE; deadT = 0;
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
            if (deadT < 150) VDP_setHorizontalScroll(BG_B, (deadT & 1) ? 4 : 0);        // temblor del fondo (150 pasos del original)
            else if (deadT == 150)
            {
                VDP_setHorizontalScroll(BG_B, 0);
                for (u8 g = 0; g < 9; g++) hudPut(hud_gameover[g], 16 + g, 14);
            }
            else if (deadT >= 400) { fadeOut(); gameOver = TRUE; }                                     // 150 + 250 pasos (original)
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
        lightUpdate();
        flakesUpdate();
        SPR_update();
        frameEnd();
        if (gameOver) break;
    }
    hiSave();
    }       // fin del bucle titulo/partida
    return 0;
}
