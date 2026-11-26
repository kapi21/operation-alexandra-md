#include "genesis.h"

__attribute__((externally_visible))
const ROMHeader rom_header = {
#if (ENABLE_BANK_SWITCH != 0)
    "SEGA SSF        ",
#elif (MODULE_MEGAWIFI != 0)
    "SEGA MEGAWIFI   ",
#else
    "SEGA MEGA DRIVE ",
#endif
    "(C)KAPI 2026.NOV",      // formato (C)XXXX AAAA.MMM
    "OPERATION ALEXANDRA - MD VERSION                ",
    "OPERATION ALEXANDRA - MD VERSION                ",
    "GM 00000000-00",        // version final: el juego no lleva numero de version (va en el README)
    0x000,
    "JD              ",
    0x00000000,
#if (ENABLE_BANK_SWITCH != 0)
    0x003FFFFF,
#else
    0x000FFFFF,
#endif
    0xE0FF0000,
    0xE0FFFFFF,
    "RA",
    0xF820,
    0x00200000,
    0x0020FFFF,
    "            ",
    "MD VERSION KAPITOSTES 2026              ",
    "JUE             "
};
