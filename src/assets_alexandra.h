#ifndef ASSETS_ALEXANDRA_H
#define ASSETS_ALEXANDRA_H

extern const unsigned char alexandra_tiles[];
extern const unsigned char palette_hero[];
extern const unsigned int alexandra_tiles_size;

// Size in bytes: 3088 bytes (or calculate dynamically if possible, but
// hardcoding for now based on file view) 12 Frames * 8 Tiles * 32 Bytes = 3072
// bytes + overhead? Let's use sizeof in .c or just hardcode checking the file
// size. From alexandra_test.h: 3089 bytes before palette.

#endif
