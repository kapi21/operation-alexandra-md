/*
 * Operation Alexandra - SMS Port
 * Graphics data header
 *
 * This file includes all converted sprite data
 */

#ifndef GFX_DATA_H
#define GFX_DATA_H

// Include converted sprite data
// Using hero_frame1 as the main player sprite for now

// Sprites
extern const unsigned char hero_frame1_data[];
extern const unsigned char hero_frame1_palette[];

#define HERO_FRAME1_WIDTH 24
#define HERO_FRAME1_HEIGHT 24
#define HERO_FRAME1_TILES 9

// Sprite data (will be loaded from converted .h file)
extern const unsigned char hero_frame1_data[];

// Palette data (16 colors adapted from CPC palette)

#endif // GFX_DATA_H
