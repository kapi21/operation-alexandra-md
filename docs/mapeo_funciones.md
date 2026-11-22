# Mapeo de Funciones: CPC → SMS

Tabla de equivalencias entre las funciones del código original (Amstrad CPC) y las funciones equivalentes para Sega Master System usando DevKitSMS.

---

## 🎮 Sistema de Sprites

### Inicialización y Gestión

| Función CPC | Función SMS | Notas |
|-------------|-------------|-------|
| `Inicializa_Sprite` | `init_sprite()` | Adaptar estructura de 26 bytes a struct C |
| `Siguiente_Sprite` | `next_sprite_frame()` | Incrementar frame de animación |
| `Asigna_Sprite_ID` | `get_sprite_by_id()` | Buscar sprite por ID |

### Renderizado

| Función CPC | Función SMS | Notas |
|-------------|-------------|-------|
| `Captura_Fondo_Pantalla` | `SMS_loadTileMap()` | SMS usa tiles, no buffer de fondo |
| `Imprime_Sprite_Pantalla` | `SMS_addSprite()` | Añadir sprite a tabla SAT |
| `Imprime_Buffer_Pantalla` | N/A | SMS maneja automáticamente con VDP |
| `Actualiza_Tabla_INT_*` | N/A | SMS usa VBlank interrupt |

**Diferencia clave:** CPC usa sprites software (guarda/restaura fondo). SMS usa sprites hardware (VDP gestiona automáticamente).

---

## 🎯 Sistema de Colisiones

### Detección de Tiles

| Función CPC | Función SMS | Notas |
|-------------|-------------|-------|
| `Puedo_Ir_a_Derecha` | `can_move_right()` | Usar `SMS_getTile()` |
| `Puedo_Ir_a_Izquierda` | `can_move_left()` | Usar `SMS_getTile()` |
| `Puedo_Ir_a_Abajo` | `can_move_down()` | Usar `SMS_getTile()` |
| `Puedo_Ir_a_Arriba` | `can_move_up()` | Usar `SMS_getTile()` |
| `Lee_Durezas_Div` | `get_tile_hardness()` | Leer de tabla de durezas |

### Colisiones entre Sprites

| Función CPC | Función SMS | Notas |
|-------------|-------------|-------|
| `rectangles_collide` | `check_aabb_collision()` | Mismo algoritmo AABB |
| `choque_malos` | `check_enemy_collision()` | Iterar sobre enemigos activos |
| `choque_disparos` | `check_bullet_collision()` | Iterar sobre proyectiles |

---

## 🏃 Lógica del Protagonista

### Estados

| Función CPC | Función SMS | Notas |
|-------------|-------------|-------|
| `Update_Prota` | `update_player()` | Loop principal del jugador |
| `Prota_reposando_UP` | `player_state_idle()` | Estado reposo |
| `Prota_andando_UP` | `player_state_walking()` | Estado caminando |
| `Prota_saltando_UP` | `player_state_jumping()` | Estado saltando |
| `Prota_cayendo_UP` | `player_state_falling()` | Estado cayendo |
| `Prota_aterrizando_UP` | `player_state_landing()` | Estado aterrizando |
| `Prota_agachando_UP` | `player_state_crouching()` | Estado agachado |
| `Prota_disparando_UP` | `player_state_shooting()` | Estado disparando |
| `Prota_muriendo_UP` | `player_state_dying()` | Estado muriendo |

### Transiciones

| Función CPC | Función SMS | Notas |
|-------------|-------------|-------|
| `inicio_reposar_Prota` | `set_player_idle()` | Cambiar a estado reposo |
| `inicio_andar_Prota` | `set_player_walking()` | Cambiar a estado andar |
| `inicio_saltar_Prota` | `set_player_jumping()` | Cambiar a estado saltar |
| `inicio_caer_Prota` | `set_player_falling()` | Cambiar a estado caer |
| `inicio_aterrizar_Prota` | `set_player_landing()` | Cambiar a estado aterrizar |
| `inicio_agachar_Prota` | `set_player_crouching()` | Cambiar a estado agachar |
| `inicio_disparar_Prota` | `set_player_shooting()` | Cambiar a estado disparar |
| `inicio_morir_Prota` | `set_player_dying()` | Cambiar a estado morir |

### Sistema de Caminos

| Función CPC | Función SMS | Notas |
|-------------|-------------|-------|
| `haz_camino` | `follow_path()` | Seguir camino predefinido |
| `PATH_SALTO` | `jump_path[]` | Array de desplazamientos Y |
| `PATH_CAIDA` | `fall_path[]` | Array de desplazamientos Y |

---

## 👾 Lógica de Enemigos

### Actualización

| Función CPC | Función SMS | Notas |
|-------------|-------------|-------|
| `Update_Babosa` | `update_slug()` | Patrullaje horizontal |
| `Update_Almeja` | `update_clam()` | Abre/cierra |
| `Update_Pulpo` | `update_octopus()` | Movimiento vertical |
| `Update_Planta` | `update_plant()` | Disparo periódico |
| `Update_Torreta` | `update_turret()` | Rotación y disparo |
| `Update_Rana` | `update_frog()` | Saltos parabólicos |

---

## 🗺️ Sistema de Niveles

### Gestión de Pantallas

| Función CPC | Función SMS | Notas |
|-------------|-------------|-------|
| `Carga_Pantalla` | `load_level()` | Cargar nivel en VRAM |
| `pantalla_derecha` | `change_screen_right()` | Cambiar a pantalla derecha |
| `pantalla_izquierda` | `change_screen_left()` | Cambiar a pantalla izquierda |
| `pantalla_arriba` | `change_screen_up()` | Cambiar a pantalla arriba |
| `pantalla_abajo` | `change_screen_down()` | Cambiar a pantalla abajo |

### Tiles y Mapas

| Función CPC | Función SMS | Notas |
|-------------|-------------|-------|
| `Imprime_Mapa` | `SMS_loadTileMap()` | Cargar mapa de tiles |
| `Imprime_Tile` | `SMS_setTile()` | Dibujar tile individual |
| `Lee_Tile` | `SMS_getTile()` | Leer tile del mapa |

---

## 🎮 Sistema de Entrada

### Lectura de Controles

| CPC (PPI 8255) | SMS (Puertos) | Notas |
|----------------|---------------|-------|
| `IN A,(PPI_A)` | `SMS_getKeysStatus()` | Leer estado de teclas |
| `JOY_UP` | `PORT_A_KEY_UP` | Arriba |
| `JOY_DOWN` | `PORT_A_KEY_DOWN` | Abajo |
| `JOY_LEFT` | `PORT_A_KEY_LEFT` | Izquierda |
| `JOY_RIGHT` | `PORT_A_KEY_RIGHT` | Derecha |
| `JOY_FIRE1` | `PORT_A_KEY_1` | Botón 1 |
| `JOY_FIRE2` | `PORT_A_KEY_2` | Botón 2 |

**Puertos SMS:**
- `$DC`: Puerto de datos (lectura de joystick)
- `$DD`: Puerto de control (configuración)

---

## 🎨 Sistema Gráfico

### Paleta de Colores

| CPC | SMS | Notas |
|-----|-----|-------|
| 16 colores de 4096 | 32 colores de 64 | Adaptar paleta |
| `OUT (GA_PORT),A` | `SMS_loadBGPalette()` | Cargar paleta de fondo |
| N/A | `SMS_loadSpritePalette()` | Cargar paleta de sprites |

### Sprites

| CPC | SMS | Notas |
|-----|-----|-------|
| 16×16 píxeles | 8×8 píxeles | Usar 4 sprites para 16×16 |
| Mode 0 (2px/byte) | 4bpp planar | Convertir formato |
| Sprites software | Sprites hardware | VDP gestiona automáticamente |

### Tiles

| CPC | SMS | Notas |
|-----|-----|-------|
| 8×8 píxeles | 8×8 píxeles | Mismo tamaño |
| Mode 0 (2px/byte) | 4bpp planar | Convertir formato |
| N/A | `SMS_loadTiles()` | Cargar tiles en VRAM |

---

## 🎵 Sistema de Sonido

### Efectos de Sonido

| CPC | SMS | Notas |
|-----|-----|-------|
| AY-3-8912 (3 canales) | SN76489 (4 canales) | Chip diferente |
| `Toca_FX` | `PSGPlayNoRepeat()` | Reproducir efecto |
| `Toca_FX_Pos` | `PSGSFXPlay()` | Efecto posicional |

### Música

| CPC | SMS | Notas |
|-----|-----|-------|
| Arkos Tracker Player | PSGlib | Biblioteca diferente |
| Formato AKS | Formato PSG | Convertir música |

---

## 🔄 Sistema de Interrupciones

### VBlank

| CPC | SMS | Notas |
|-----|-----|-------|
| `IM 1` | `SMS_VDPturnOnFeature(VDPFEATURE_FRAMEIRQ)` | Activar interrupción VBlank |
| Tabla_INT | N/A | SMS usa callback directo |
| `Ejecuta_ISP` | En VBlank callback | Actualizar sprites |
| `Ejecuta_IBP` | N/A | VDP gestiona automáticamente |
| `Ejecuta_CFP` | N/A | VDP gestiona automáticamente |
| `Ejecuta_UPD` | En main loop | Lógica de juego |

**Diferencia clave:** CPC usa tabla de interrupciones para gestionar sprites software. SMS usa VBlank para sincronizar y VDP gestiona sprites hardware.

---

## 📊 Conversión de Datos

### Sprites .bin → SMS

```c
// CPC Mode 0: 2 píxeles por byte (4 bits cada uno)
// SMS 4bpp planar: 4 planos de 1 bit por píxel

void convert_cpc_sprite_to_sms(uint8_t *cpc_data, uint8_t *sms_data) {
    // Para cada línea de 8 píxeles
    for (int y = 0; y < 16; y++) {
        uint8_t plane0 = 0, plane1 = 0, plane2 = 0, plane3 = 0;
        
        // Para cada byte (2 píxeles)
        for (int x = 0; x < 4; x++) {
            uint8_t byte = cpc_data[y * 4 + x];
            
            // Extraer píxel izquierdo (bits 7-4)
            uint8_t px_left = (byte >> 4) & 0x0F;
            plane0 |= ((px_left & 0x01) << (7 - x*2));
            plane1 |= ((px_left & 0x02) << (6 - x*2));
            plane2 |= ((px_left & 0x04) << (5 - x*2));
            plane3 |= ((px_left & 0x08) << (4 - x*2));
            
            // Extraer píxel derecho (bits 3-0)
            uint8_t px_right = byte & 0x0F;
            plane0 |= ((px_right & 0x01) << (6 - x*2));
            plane1 |= ((px_right & 0x02) << (5 - x*2));
            plane2 |= ((px_right & 0x04) << (4 - x*2));
            plane3 |= ((px_right & 0x08) << (3 - x*2));
        }
        
        // Escribir 4 planos
        sms_data[y * 4 + 0] = plane0;
        sms_data[y * 4 + 1] = plane1;
        sms_data[y * 4 + 2] = plane2;
        sms_data[y * 4 + 3] = plane3;
    }
}
```

### Paleta CPC → SMS

```c
// CPC: 16 colores de 4096 (12 bits RGB)
// SMS: 32 colores de 64 (6 bits RGB)

uint8_t convert_cpc_color_to_sms(uint16_t cpc_color) {
    // CPC: RRRRGGGGBBBB (12 bits)
    // SMS: 00BBGGRR (6 bits)
    
    uint8_t r = (cpc_color >> 8) & 0x0F;  // 4 bits R
    uint8_t g = (cpc_color >> 4) & 0x0F;  // 4 bits G
    uint8_t b = cpc_color & 0x0F;         // 4 bits B
    
    // Reducir de 4 bits a 2 bits (dividir por 4)
    r = (r >> 2) & 0x03;
    g = (g >> 2) & 0x03;
    b = (b >> 2) & 0x03;
    
    // Formato SMS: 00BBGGRR
    return (b << 4) | (g << 2) | r;
}
```

---

## 🔧 Optimizaciones Necesarias

### Rendimiento

| Problema | Solución |
|----------|----------|
| SMS ~10% más lenta que CPC | Reducir sprites simultáneos si es necesario |
| Colisiones pixel-perfect lentas | Usar bounding boxes más grandes |
| Muchos tiles animados | Limitar animaciones a tiles visibles |

### Memoria

| Problema | Solución |
|----------|----------|
| VRAM limitada (16KB) | Comprimir tiles, reutilizar gráficos |
| RAM limitada (8KB) | Optimizar estructuras de datos |
| ROM limitada (256KB) | Comprimir niveles, música |

---

## 📝 Notas de Implementación

### Prioridades de Port

1. **Alta prioridad:**
   - Sistema de sprites (crítico)
   - Sistema de colisiones (crítico)
   - Lógica del protagonista (crítico)
   - Sistema de tiles (crítico)

2. **Media prioridad:**
   - Lógica de enemigos
   - Sistema de disparos
   - Cambio de pantallas
   - Efectos de sonido

3. **Baja prioridad:**
   - Música
   - Animaciones complejas
   - Efectos visuales
   - Menús

### Diferencias Arquitectónicas Clave

| Aspecto | CPC | SMS | Impacto |
|---------|-----|-----|---------|
| Sprites | Software (buffer) | Hardware (VDP) | Alto - Simplifica código |
| Resolución | 160×200 | 256×192 | Medio - Ajustar scroll |
| Velocidad CPU | 4 MHz | 3.58 MHz | Medio - Optimizar |
| VRAM | 16KB | 16KB | Bajo - Mismo tamaño |
| Colores | 16 de 4096 | 32 de 64 | Bajo - Adaptar paleta |

---

## 🔗 Referencias

- [DevKitSMS Documentation](https://github.com/sverx/devkitsms/wiki)
- [SMS Power! Development](https://www.smspower.org/Development/Index)
- [SMS VDP Programming](https://www.smspower.org/Development/VDPRegisters)
- [PSGlib Documentation](https://github.com/sverx/PSGlib)
