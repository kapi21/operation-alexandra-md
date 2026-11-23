#ifndef SOUND_H
#define SOUND_H
#include <genesis.h>
#include "sound_data.h"
// efectos del original (SONIDOS de H Data.asm) + FX_EXP_HEROE sintetizado
enum { FX_DISPARO_PROTA, FX_SALTO, FX_ATERRIZAJE, FX_EXP_PEQUENA, FX_EXP_GRANDE, FX_DISP_ARTEFACTO, FX_DISP_BIOLOGICO, FX_IMP_ART_CERRADO,
       FX_IMP_ART_ABIERTO, FX_IMP_BIOLOGICO, FX_IMP_DISP_PROTA, FX_IMP_ENEM_PROTA, FX_ABRE_PUERTA, FX_COGER_OBJETO, FX_USAR_OBJETO,
       FX_MENU_ESC, FX_MENU_OPCION, FX_TEXTO, FX_PRESS_FIRE, FX_DISPARO_PROTA_L, FX_EXP_HEROE };
void soundInit(void);                    // PSG, YM2612 y la HInt que lleva el sonido
void fxPlay(u8 id);                      // encola un efecto (el YM solo se toca desde la HInt)
void songPlay(const SongDef* sg);
void soundStop(void);
void msuInit(void);                      // detecta MSU-MD (llamar antes de soundInit); msuOn = hay musica en CD
extern bool msuOn;
void soundSource(bool cd);               // musica del CD (si hay MSU-MD) o FM; se aplica en la proxima cancion
void soundVolume(u8 music, u8 fx);        // 0..7 (opciones)
void soundClick(const u8* f3);           // intro: canal FM 1 con los chasquidos del fotograma actual (NULL = la cancion)
typedef struct { u8 fbAlg; u8 op[4][6]; } FmPatch;      // por operador: DT|MUL, TL, RS|AR, AM|D1R, D2R, SL|RR
extern FmPatch fmPatches[7];             // timbres que suenan (RAM); el taller de timbres (menus.c) los edita en vivo
void patchTouch(u8 pat);                 // avisa a la HInt de que recargue el parche en los canales que lo usan
void patchesDefault(void);               // timbres de fabrica
void patchesLoad(void);                  // los guardados en la SRAM o, si no hay, los de fabrica
void patchesSave(void);
void patchesErase(void);                 // borra los guardados (vuelve a los de fabrica al arrancar)
#endif
