#ifndef INTRO_DATA_H
#define INTRO_DATA_H
#include <genesis.h>
#include "sound_data.h"
// Generado por tools/export_md_intro.py
#define LD_NTILES 776
#define IN_NTILES 570
#define IN_FRAMES 3478
#define IN_NPALS 97
extern const u16 ld_pal[17];            // pantalla de carga: 16 tintas + borde (colores MD)
extern const u32 ld_tiles[][8];
extern const u16 ld_map[1000];       // 40x25, indice de tile
extern const u32 in_tiles[][8];
extern const u16 in_fev[IN_FRAMES + 1]; // primer cambio de cada fotograma en in_ev
extern const u16 in_ev[];               // pares (celda 0..999, tile)
extern const u16 in_palf[IN_NPALS];     // fotograma de cada cambio de paleta
extern const u16 in_pals[IN_NPALS][17];
#define IN_NPAGES 8
extern const u16 in_pages[IN_NPAGES][3];  // por pagina: fotograma en que empieza a escribir, en que espera (triangulo) y en que funde
extern const u8 in_click[];              // chasquidos del dialogo: 3 bytes por fotograma (canal FM 1: freq u16, TL | 0x80 = re-disparo)
extern const SongDef song_intro;         // musica de la intro (canales B y C del AY)
#endif
