// generado por tools/export_md_kap.py
#ifndef KAP_DATA_H
#define KAP_DATA_H
#include <genesis.h>
#define KAP_W 3
#define KAP_H 2
#define KAP_NTILES 6
extern const u32 kap_tiles[KAP_NTILES][8];
extern const u16 kap_pal[16];
// pantalla de carga: 36x27 px en dos sprites (4x4 tiles + 1x4 tiles a su derecha)
#define KAPL_W 36
#define KAPL_H 27
#define KAPL_NTILES 20
extern const u32 kapl_tiles[KAPL_NTILES][8];
extern const u16 kapl_pal[16];
#endif
