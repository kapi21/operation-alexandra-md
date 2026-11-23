// Enemigos y sus balas (sacado de main.c): aparicion, patrulla, animacion, disparos, impactos y contacto con el heroe.
#include <genesis.h>
#include "resources.h"
#include "world_data.h"
#include "sound.h"
#include "game.h"
#include "play.h"

#define MAX_EBULLETS  3        // DISPARO2..4 del original (disparos enemigos)
#define ENEMY_HP      3
#define FLASH_FRAMES  4      // destello blanco al recibir un disparo
static const s16 EBSPEED_BY_DIFF[3] = { 384, 512, 768 };   // velocidad de las balas enemigas (1/256 px por fotograma): 1,5 / 2 / 3

typedef struct { bool alive; s16 x, y, min, max; s8 dir; u8 hp, t, exT; Sprite* spr; Sprite* ex; Sprite* ft;
                 u8 type, w, h, ph, step, cad, fl, frm, tm, ji; bool vert; u16 cd, acc; } Enemy;
typedef struct { bool on; u8 kind, pi; s8 sgn; s16 x, y; s32 fx, fy, vx, vy; Sprite* spr; } EBullet;   // kind 0 recta, 1 parabola (plantas)

static Enemy  enemies[MAX_ENEMIES];
static EBullet ebullets[MAX_EBULLETS];

bool feetAt(s16 px, s16 py)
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
const u8 EXSEQ[7] = { 0, 0, 1, 2, 3, 4, 5 };              // fotogramas de la explosion (7 pasos)

void enemiesClear(void)
{
    for (u8 i = 0; i < MAX_ENEMIES; i++)
    {
        Enemy* e = &enemies[i];
        if (e->spr) { SPR_releaseSprite(e->spr); e->spr = NULL; }
        if (e->ex)  { SPR_releaseSprite(e->ex);  e->ex = NULL; }
        if (e->ft)  { SPR_releaseSprite(e->ft);  e->ft = NULL; }
        e->alive = FALSE;
    }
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
    kills++;
    score += (e->type == EN_TORRETA) ? 10 : (e->type == EN_PLANTA) ? 3 : (e->type == EN_PULPO) ? 5 : (e->type == EN_BOMBONA) ? 0 : (e->type == EN_ALMEJA || e->type == EN_DISPARADOR) ? 4 : 1;   // PUNTOS_*
    if (score > hiScore) hiScore = score;
    return TRUE;
}

// bala del heroe en (px, py): 0 no toca a nadie, 1 toca a un enemigo, 2 lo mata (puntos: refrescar el HUD)
u8 enemiesShot(s16 px, s16 py)
{
    for (u8 k = 0; k < MAX_ENEMIES; k++)
    {
        Enemy* e = &enemies[k];
        if (hitEnemy(e, px, py)) return enemyHit(e) ? 2 : 1;
    }
    return 0;
}

void enemiesKill(u8 type)          // pruebas: destruye los enemigos de un tipo
{
    for (u8 k = 0; k < MAX_ENEMIES; k++) if (enemies[k].alive && enemies[k].type == type) killEnemy(&enemies[k]);
}

// crea el enemigo i de la pantalla actual (sprite incluido)
void spawnEnemy(u8 i)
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

// Un fotograma de todos los enemigos y sus balas: patrulla, animacion, disparos y contacto con el heroe (x, y = esquina del sprite).
// Devuelve TRUE si el heroe recibe dano; shotDir = direccion x de la bala que le ha dado (0 si no fue una bala).
bool enemiesUpdate(s16 x, s16 y, bool crouch, bool flip, bool dead, u8 invuln, u8 tick, s8* shotDir)
{
    bool hurt = FALSE;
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
        if (!gone && !invuln && !dead && eb->x + 4 >= x + HB_L && eb->x + 4 <= x + HB_R && eb->y + 4 >= y + (crouch ? 8 : 0) && eb->y + 4 <= y + HB_H) { hurt = TRUE; gone = TRUE; *shotDir = (eb->kind == 1) ? eb->sgn : (eb->vx > 0 ? 1 : eb->vx < 0 ? -1 : 0); if (!*shotDir) *shotDir = flip ? -1 : 1; }
        if (gone) { SPR_releaseSprite(eb->spr); eb->on = FALSE; }
        else SPR_setPosition(eb->spr, eb->x, eb->y);
    }
    return hurt;
}
