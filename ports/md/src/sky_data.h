#ifndef SKY_DATA_H
#define SKY_DATA_H
#include <genesis.h>
// Generado por tools/export_md_sky.py
#define SKY_NTILES 158
#define SKY_MOUNT_ROWS 4
#define SKY_CLOUD_ROWS 2
extern const u32 sky_tiles[SKY_NTILES][8];
extern const u16 sky_pal[16];                           // indices 2-13 (los demas no se usan)
extern const u8 sky_mount[SKY_MOUNT_ROWS][64], sky_cloud[SKY_CLOUD_ROWS][64];   // tile de cada celda (0 = cielo liso)
#endif
