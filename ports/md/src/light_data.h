#ifndef LIGHT_DATA_H
#define LIGHT_DATA_H
#include <genesis.h>
// indice = (B<<6)|(G<<3)|R con niveles 0..7; valor = color MD oscurecido (penumbra del original)
extern const u16 dark_lut[512];
#endif
