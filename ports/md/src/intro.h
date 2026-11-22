#ifndef INTRO_H
#define INTRO_H
#include <genesis.h>
// pantalla de carga e intro del original (tools/export_md_intro.py)
bool loaderScreen(void);     // TRUE si se pulso un boton (salta tambien la intro)
void introPlay(void);
void cpcEnd(void);           // deja el VDP como lo espera el juego
#endif
