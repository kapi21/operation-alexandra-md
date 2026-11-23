#ifndef LANG_DATA_H
#define LANG_DATA_H
#include <genesis.h>
// Generado por tools/export_md_texts.py
#define NUM_LANGS 3
#define NUM_TEXTS 85
enum { LANG_EN, LANG_ES, LANG_FR };
enum {
    T_TEXTO1 = 0,   // 3 lineas
    T_TEXTO2 = 3,   // 3 lineas
    T_TEXTO3 = 6,   // 3 lineas
    T_TEXTO4 = 9,   // 3 lineas
    T_TEXTO5 = 12,   // 3 lineas
    T_TEXTO6 = 15,   // 3 lineas
    T_TEXTO7 = 18,   // 3 lineas
    T_PAUSE = 21,
    T_CONTINUE = 22,
    T_EXIT = 23,
    T_MAPHINT = 24,
    T_S_TITLE = 25,
    T_S_TIME = 26,
    T_S_KILLS = 27,
    T_S_ITEMS = 28,
    T_S_AREAS = 29,
    T_S_BEST = 30,
    T_S_RECORD = 31,
    T_S_FAILED = 32,
    T_END = 33,   // 5 lineas
    T_BEST = 38,
    T_LAST = 39,
    T_M_START = 40,
    T_M_OPTIONS = 41,
    T_M_CREDITS = 42,
    T_C_ORIGINAL = 43,
    T_C_PROGRAM = 44,
    T_C_GFX = 45,
    T_C_SOUND = 46,
    T_C_TESTING = 47,
    T_C_MD = 48,
    T_C_THANKS = 49,
    T_CAST = 50,
    T_N_HERO = 51,
    T_N_HERO2 = 52,
    T_N_SLUG = 53,
    T_N_FROG = 54,
    T_N_CLAM = 55,
    T_N_PLANT = 56,
    T_N_CANNON = 57,
    T_N_TURRET = 58,
    T_N_OCTOPUS = 59,
    T_N_EYE = 60,
    T_O_TITLE = 61,
    T_O_LANGUAGE = 62,
    T_O_LANGNAME = 63,
    T_O_MUSIC = 64,
    T_O_SFX = 65,
    T_O_DIFFICULTY = 66,
    T_O_EASY = 67,
    T_O_NORMAL = 68,
    T_O_HARD = 69,
    T_O_BUTTONS = 70,
    T_O_UPJUMP = 71,
    T_O_ON = 72,
    T_O_OFF = 73,
    T_O_MDMODE = 74,
    T_O_SOUNDTEST = 75,
    T_O_SONG = 76,
    T_O_FX = 77,
    T_O_INTRO = 78,
    T_O_CLEAR = 79,
    T_O_BACK = 80,
    T_O_SURE = 81,
    T_O_YES = 82,
    T_O_NO = 83,
    T_DEVMODE = 84,
};
extern const char* const texts[NUM_LANGS][NUM_TEXTS];
#endif
