#ifndef HUD_DATA_H
#define HUD_DATA_H
#include <genesis.h>
#define HUD_NTILES 174
#define HUD_COLS 40
#define HUD_ROWS 5
extern const u16 hud_pal[16];
extern const u32 hud_tiles[][8];
extern const u16 hud_map[HUD_COLS*HUD_ROWS];
extern const u16 hud_bar_top[3], hud_bar_bot[3], hud_empty[2], hud_dig_pur[10], hud_dig_red[10], hud_gameover[9], hud_icon_lata[4], hud_icon_valvula[4], hud_font[64], hud_tri[1], hud_font_pur[26], hud_font_r1[26];
#endif
