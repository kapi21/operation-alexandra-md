#include "sms.h"

// 1. TU ARRAY DE TILES (Asegúrate de que 'alexandra_tiles' está en assets.c o pégalo aquí)
extern const unsigned char alexandra_tiles[]; 

// 2. PALETA DE EMERGENCIA (Colores chillones para ver si o si)
const unsigned char debug_palette[] = {
    0x00, // Color 0: Transparente (SIEMPRE)
    0x3F, // Color 1: BLANCO (Para ver el cuerpo si o si)
    0x03, // Color 2: ROJO
    0x30, // Color 3: AZUL
    0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C 
};

void main(void) {
    // A. APAGAR PANTALLA (Protocolo de seguridad VDP)
    SMS_displayOff();
    
    // B. CARGAR DATOS
    // Cargamos la paleta en la ranura de SPRITES
    SMS_loadSpritePalette(debug_palette);
    
    // Cargamos a Alexandra en la posición 10
    // (Ponemos 96 tiles por seguridad, aunque sean menos)
    SMS_loadTiles(alexandra_tiles, 10, 96);
    
    // C. TRUCO DEL BORDE (DEBUG VISUAL)
    // Ponemos el borde de la pantalla en AZUL (Color 3 de la paleta)
    // Si ves un marco azul, la CPU está viva.
    SMS_setBackdropColor(3); 
    
    // D. ENCENDER PANTALLA
    SMS_displayOn();
    
    // Forzamos sprites 8x16 (Alexandra usa 16x32, así que son 2 sprites de alto)
    SMS_useSprites16x16(); 

    for(;;) {
        SMS_initSprites();
        
        // E. DIBUJAR (FORZADO)
        // Dibujamos en 100,100 usando el tile 10 (donde cargamos)
        // Usamos el color 1 (BLANCO) para asegurar contraste
        
        // Parte Superior
        SMS_addSprite(100, 100, 10);      // Tile 10
        SMS_addSprite(108, 100, 12);      // Tile 12
        
        // Parte Inferior (16 pixels más abajo)
        SMS_addSprite(100, 116, 14);      // Tile 14
        SMS_addSprite(108, 116, 16);      // Tile 16

        SMS_finalizeSprites();
        SMS_waitForVBlank();
    }
}