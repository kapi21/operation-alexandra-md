#ifndef LANG_DATA_H
#define LANG_DATA_H
#include <genesis.h>
// Generado por tools/export_md_texts.py
#define NUM_LANGS 3
#define NUM_TEXTS 76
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
    T_END = 24,   // 5 lineas
    T_BEST = 29,
    T_LAST = 30,
    T_M_START = 31,
    T_M_OPTIONS = 32,
    T_M_CREDITS = 33,
    T_C_ORIGINAL = 34,
    T_C_PROGRAM = 35,
    T_C_GFX = 36,
    T_C_SOUND = 37,
    T_C_TESTING = 38,
    T_C_MD = 39,
    T_C_THANKS = 40,
    T_CAST = 41,
    T_N_HERO = 42,
    T_N_HERO2 = 43,
    T_N_SLUG = 44,
    T_N_FROG = 45,
    T_N_CLAM = 46,
    T_N_PLANT = 47,
    T_N_CANNON = 48,
    T_N_TURRET = 49,
    T_N_OCTOPUS = 50,
    T_N_EYE = 51,
    T_O_TITLE = 52,
    T_O_LANGUAGE = 53,
    T_O_LANGNAME = 54,
    T_O_MUSIC = 55,
    T_O_SFX = 56,
    T_O_DIFFICULTY = 57,
    T_O_EASY = 58,
    T_O_NORMAL = 59,
    T_O_HARD = 60,
    T_O_BUTTONS = 61,
    T_O_UPJUMP = 62,
    T_O_ON = 63,
    T_O_OFF = 64,
    T_O_MDMODE = 65,
    T_O_SOUNDTEST = 66,
    T_O_SONG = 67,
    T_O_FX = 68,
    T_O_INTRO = 69,
    T_O_CLEAR = 70,
    T_O_BACK = 71,
    T_O_SURE = 72,
    T_O_YES = 73,
    T_O_NO = 74,
    T_DEVMODE = 75,
};
extern const char* const texts[NUM_LANGS][NUM_TEXTS];
#endif
