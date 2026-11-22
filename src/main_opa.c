#include "SMSlib.h"
#include "assets_alexandra.h"
#include "assets_maps.h"
#include "map_data.h"
#include "palette_bg.h"

#define DIR_RIGHT 0
#define DIR_LEFT  1

#define STATE_IDLE    0
#define STATE_WALKING 1

#define MAP_WIDTH_TILES  40
#define VIEW_WIDTH_TILES 32
#define VIEW_HEIGHT_TILES 24
// Máx scroll en píxeles: (40 - 32) tiles × 8 px/tile = 64 px
#define MAX_SCROLL_PX    ((MAP_WIDTH_TILES - VIEW_WIDTH_TILES) * 8)
// Posición X del jugador que ancla la cámara (pixel en pantalla)
#define CAMERA_ANCHOR    120

// ------------------------------------------------------------------
// Espejado horizontal de tiles para la animación "mirando a la izq."
// ------------------------------------------------------------------
static unsigned char reverse_bits(unsigned char b) {
  b = ((b & 0xF0) >> 4) | ((b & 0x0F) << 4);
  b = ((b & 0xCC) >> 2) | ((b & 0x33) << 2);
  b = ((b & 0xAA) >> 1) | ((b & 0x55) << 1);
  return b;
}

static void load_mirrored_tiles(const unsigned char *src,
                                 unsigned int tilefrom,
                                 unsigned int num_tiles) {
  unsigned char tmp[32];
  unsigned int t;
  int i;
  for (t = 0; t < num_tiles; t += 2) {
    for (i = 0; i < 32; i++) tmp[i] = reverse_bits(src[(t + 1) * 32 + i]);
    SMS_loadTiles(tmp, tilefrom + t, 32);
    for (i = 0; i < 32; i++) tmp[i] = reverse_bits(src[t * 32 + i]);
    SMS_loadTiles(tmp, tilefrom + t + 1, 32);
  }
}

// ------------------------------------------------------------------
// Meta-sprite del protagonista: 16×32 px = 2×4 tiles de 8×8
// ------------------------------------------------------------------
static void draw_player(int x, int y, int frame, int direction) {
  int base = (direction == DIR_RIGHT) ? 10 : 106;
  int t = base + frame * 8;
  SMS_addSprite(x,     y,      t);
  SMS_addSprite(x + 8, y,      t + 1);
  SMS_addSprite(x,     y + 8,  t + 2);
  SMS_addSprite(x + 8, y + 8,  t + 3);
  SMS_addSprite(x,     y + 16, t + 4);
  SMS_addSprite(x + 8, y + 16, t + 5);
  SMS_addSprite(x,     y + 24, t + 6);
  SMS_addSprite(x + 8, y + 24, t + 7);
}

// ------------------------------------------------------------------
// Scroll suave mediante nametable circular
//
// La nametable (32 cols) actúa como buffer circular.  El tile del mapa
// con índice `m` se guarda en la columna NT `m % 32`.  El registro
// ScrollX del VDP usa complemento a 256 para desplazar a la izquierda:
//   ScrollX = (256 - scroll_px) & 0xFF
// ------------------------------------------------------------------
static unsigned int nt_col_buf[VIEW_HEIGHT_TILES];

// Escribe una columna del mapa en la columna nt_col de la nametable.
static void write_nt_col(unsigned char nt_col, unsigned char map_col) {
  unsigned char y;
  for (y = 0; y < VIEW_HEIGHT_TILES; y++) {
    nt_col_buf[y] = map_pantalla18[(unsigned int)y * MAP_WIDTH_TILES + map_col];
  }
  SMS_loadTileMapColumn(nt_col, 0, nt_col_buf, VIEW_HEIGHT_TILES);
}

// Carga inicial: tiles 0..31 del mapa en columnas 0..31 de la NT.
static void init_nametable(void) {
  unsigned char c;
  for (c = 0; c < VIEW_WIDTH_TILES; c++) {
    write_nt_col(c, c);
  }
}

// Devuelve scroll_px acotado a [0, MAX_SCROLL_PX].
static int clamp_scroll(int v) {
  if (v < 0)              return 0;
  if (v > MAX_SCROLL_PX)  return MAX_SCROLL_PX;
  return v;
}

// ------------------------------------------------------------------
// Main
// ------------------------------------------------------------------
void main(void) {
  SMS_init();
  SMS_VRAMmemsetW(0, 0x0000, 0x4000);

  SMS_useFirstHalfTilesforSprites(1);
  SMS_setSpriteMode(SPRITEMODE_NORMAL);

  SMS_displayOff();

  SMS_loadSpritePalette(palette_hero);
  SMS_loadBGPalette(palette_bg);

  SMS_loadTiles(alexandra_tiles, 10, alexandra_tiles_size);
  SMS_loadTiles(assets_maps_tiles, 256, assets_maps_tiles_size);
  load_mirrored_tiles(alexandra_tiles, 106, 96);

  SMS_setBackdropColor(0);
  init_nametable();

  SMS_displayOn();

  int  player_x    = 120;
  int  player_y    = 90;
  int  scroll_px   = 0;
  int  direction   = DIR_RIGHT;
  int  anim_state  = STATE_IDLE;
  int  anim_frame  = 1;
  int  anim_timer  = 0;

  for (;;) {
    // ------ Leer controles ----------------------------------------
    unsigned int keys   = SMS_getKeysStatus();
    int          moving = 0;

    if (keys & PORT_A_KEY_LEFT)  { player_x--; direction = DIR_LEFT;  moving = 1; }
    if (keys & PORT_A_KEY_RIGHT) { player_x++; direction = DIR_RIGHT; moving = 1; }
    if (keys & PORT_A_KEY_UP)    { player_y--;                        moving = 1; }
    if (keys & PORT_A_KEY_DOWN)  { player_y++;                        moving = 1; }

    // ------ Límites del nivel ------------------------------------
    if (player_x < 0)   player_x = 0;
    if (player_x > 304) player_x = 304;
    if (player_y < 32)  player_y = 32;
    if (player_y > 160) player_y = 160;

    // ------ Cámara -----------------------------------------------
    int new_scroll = clamp_scroll(player_x - CAMERA_ANCHOR);

    // ------ Animación del protagonista ---------------------------
    if (moving) {
      anim_state = STATE_WALKING;
      if (++anim_timer > 8) {
        anim_timer = 0;
        if (++anim_frame > 3) anim_frame = 0;
      }
    } else {
      anim_state = STATE_IDLE;
      anim_frame = 1;
      anim_timer = 0;
    }
    (void)anim_state;

    // ===== INICIO VBLANK (todas las escrituras a VRAM aquí) ======
    SMS_waitForVBlank();

    // Actualizar nametable circular si la cámara cruzó un tile
    if (new_scroll != scroll_px) {
      unsigned char old_cam = (unsigned char)(scroll_px  >> 3);
      unsigned char new_cam = (unsigned char)(new_scroll >> 3);

      if (new_cam > old_cam) {
        // Avance a la derecha: la columna NT que "sale" por la izq.
        // se reutiliza para el tile nuevo que entra por la dcha.
        // VIEW_WIDTH_TILES = 32 = 2^5, así que % 32 = & 31 (sin división)
        unsigned char nt_col  = old_cam & 31;
        unsigned char map_col = new_cam + VIEW_WIDTH_TILES - 1;
        write_nt_col(nt_col, map_col);
      } else {
        // Retroceso a la izquierda: análogo al revés.
        unsigned char nt_col  = (old_cam + VIEW_WIDTH_TILES - 1) & 31;
        unsigned char map_col = new_cam;
        write_nt_col(nt_col, map_col);
      }
      scroll_px = new_scroll;
    }

    // ScrollX = complemento a 256 → desplaza fondo a la izquierda
    SMS_setBGScrollX((unsigned char)(256 - scroll_px));

    // Sprites
    SMS_initSprites();
    draw_player(player_x - scroll_px, player_y, anim_frame, direction);
    SMS_finalizeSprites();
    SMS_copySpritestoSAT();
    // ===== FIN VBLANK ============================================
  }
}

SMS_EMBED_SEGA_ROM_HEADER(9999, 0);
SMS_EMBED_SDSC_HEADER_AUTO_DATE(1, 0, "opa_test", "Test Opa", "Test");
