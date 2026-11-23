#ifndef LANG_DATA_H
#define LANG_DATA_H
#include <genesis.h>
// Generado por tools/export_md_texts.py
#define NUM_LANGS 3
#define NUM_TEXTS 77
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
    T_END = 25,   // 5 lineas
    T_BEST = 30,
    T_LAST = 31,
    T_M_START = 32,
    T_M_OPTIONS = 33,
    T_M_CREDITS = 34,
    T_C_ORIGINAL = 35,
    T_C_PROGRAM = 36,
    T_C_GFX = 37,
    T_C_SOUND = 38,
    T_C_TESTING = 39,
    T_C_MD = 40,
    T_C_THANKS = 41,
    T_CAST = 42,
    T_N_HERO = 43,
    T_N_HERO2 = 44,
    T_N_SLUG = 45,
    T_N_FROG = 46,
    T_N_CLAM = 47,
    T_N_PLANT = 48,
    T_N_CANNON = 49,
    T_N_TURRET = 50,
    T_N_OCTOPUS = 51,
    T_N_EYE = 52,
    T_O_TITLE = 53,
    T_O_LANGUAGE = 54,
    T_O_LANGNAME = 55,
    T_O_MUSIC = 56,
    T_O_SFX = 57,
    T_O_DIFFICULTY = 58,
    T_O_EASY = 59,
    T_O_NORMAL = 60,
    T_O_HARD = 61,
    T_O_BUTTONS = 62,
    T_O_UPJUMP = 63,
    T_O_ON = 64,
    T_O_OFF = 65,
    T_O_MDMODE = 66,
    T_O_SOUNDTEST = 67,
    T_O_SONG = 68,
    T_O_FX = 69,
    T_O_INTRO = 70,
    T_O_CLEAR = 71,
    T_O_BACK = 72,
    T_O_SURE = 73,
    T_O_YES = 74,
    T_O_NO = 75,
    T_DEVMODE = 76,
};
extern const char* const texts[NUM_LANGS][NUM_TEXTS];
#endif
