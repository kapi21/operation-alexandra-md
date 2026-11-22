#ifndef HUD_DATA_H
#define HUD_DATA_H
#include <genesis.h>
#define HUD_NCHARS 72
#define HUD_NTILES 205
#define HUD_COLS 40
#define HUD_ROWS 5
extern const u16 hud_pal[16];
extern const u32 hud_tiles[][8];
extern const u16 hud_map[HUD_COLS*HUD_ROWS];
extern const u16 hud_bar_top[3], hud_bar_bot[3], hud_empty[2], hud_dig_pur[10], hud_dig_red[10], hud_gameover[9], hud_icon_lata[4], hud_icon_valvula[4], hud_font[HUD_NCHARS], hud_tri[1], hud_font_pur[HUD_NCHARS], hud_font_r1[HUD_NCHARS];   // fuentes: indice = codigo - 32 (ASCII 32..95 y 96.. = letras extra, ver export_md_texts.py)
#endif
