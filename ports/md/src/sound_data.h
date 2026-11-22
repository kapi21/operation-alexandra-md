#ifndef SOUND_DATA_H
#define SOUND_DATA_H
#include <genesis.h>
// Generado por tools/export_md_sound.py. Musica: 7 bytes por fotograma (3 tonos u16 + ruido u8); efectos: 3 bytes (tono u16 del canal + ruido u8)
typedef struct { const u8* data; u16 frames; u16 loopTo; u8 patch[3]; } SongDef;   // musica FM: 10 bytes por fotograma; patch = parche FM de cada canal
typedef struct { const u8* data; u16 frames; u8 ch; } FxDef;
#define NUM_FX 27
extern const SongDef song_menu, song_ingame;
extern const FxDef fxs[NUM_FX];
extern const u8 fxPatch[NUM_FX];   // parche FM de cada efecto
#endif
