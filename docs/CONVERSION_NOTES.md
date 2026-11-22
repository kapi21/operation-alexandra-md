# Notas de Conversión: Amstrad CPC 64 KB → Sega Master System

> **Corrección 2026-11-17:** el original es **CPC clásico** (Mode 0, Gate Array + CRTC), no ASIC Plus. Sprites = software. SMS sigue siendo un mal destino para el juego completo (256 px vs ~320 lógicos); estas notas documentan el experimento SMS.

## Diferencias de Hardware

### CPU y Velocidad

| Característica | Amstrad CPC 64 KB | Sega Master System |
|----------------|-------------------|---------------------|
| CPU            | Z80 @ 4 MHz       | Z80 @ 3.58 MHz      |
| RAM            | 64 KB (juego)     | 8 KB                |
| VRAM           | Compartida (RAM)  | 16 KB dedicada      |

**Implicaciones:**
- SMS es ~10% más lenta
- Mucho menos RAM disponible para código/datos
- VRAM dedicada facilita gestión gráfica (pero obliga a tiles/sprites VDP)

### Sistema de Video

| Característica | CPC Mode 0       | SMS                 |
|----------------|------------------|---------------------|
| Chip           | Gate Array+CRTC  | VDP (TMS9918-like)  |
| Resolución     | 160x200 (≈320 lógico) | 256x192        |
| Sprites        | Software         | 64 de 8x8           |
| Colores        | 16 tintas HW     | 16 de 64            |
| Paletas        | 1 global         | 2 (BG + Sprites)    |

### Sprites: software CPC → meta-sprites SMS 8×8

El CPC pinta sprites en software (tamaños variables, p. ej. 16×16 o 12×24). En SMS cada bloque 8×8 es un sprite VDP; un objeto 16×16 usa 4 sprites:

```
CPC (1 sprite):          SMS (4 sprites):
+--------+               +----+----+
|        |               | 0  | 1  |
|  16x16 |      →        +----+----+
|        |               | 2  | 3  |
+--------+               +----+----+
```

**Código de ejemplo:**
```c
// Dibujar sprite compuesto de 16x16
void draw_sprite_16x16(unsigned char x, unsigned char y, unsigned char tile) {
    SMS_addSprite(x,     y,     tile);      // Superior izquierdo
    SMS_addSprite(x + 8, y,     tile + 1);  // Superior derecho
    SMS_addSprite(x,     y + 8, tile + 2);  // Inferior izquierdo
    SMS_addSprite(x + 8, y + 8, tile + 3);  // Inferior derecho
}
```

## Conversión de Paletas

### Formato de Color

**CPC (tintas Gate Array / valores HW en ASM):** el juego guarda índices de tinta hardware (`0x40`–`0x5F`), no RGB Plus de 12 bits. Ver `tools/gen_sprite_palette.py`.

**Referencia Plus ASIC (12-bit RGB) — no aplica al motor de Alexandra:**
```
0000BBBBGGGGRRRR
  4 bits por canal = 4096 colores
```

**SMS (6-bit RGB):**
```
--BBGGRR
  2 bits por canal = 64 colores
```

### Algoritmo de Conversión

```python
def cpc_to_sms_color(cpc_color):
    # Extraer canales CPC (4 bits cada uno)
    r = (cpc_color >> 0) & 0x0F
    g = (cpc_color >> 4) & 0x0F
    b = (cpc_color >> 8) & 0x0F
    
    # Convertir a 8-bit
    r8 = (r << 4) | r
    g8 = (g << 4) | g
    b8 = (b << 4) | b
    
    # Reducir a 2 bits por canal (SMS)
    sms_r = (r8 >> 6) & 0x03
    sms_g = (g8 >> 6) & 0x03
    sms_b = (b8 >> 6) & 0x03
    
    # Formato SMS: --BBGGRR
    return (sms_b << 4) | (sms_g << 2) | sms_r
```

### Tabla de Conversión de Paleta Estándar

| CPC Index | CPC RGB (hex) | SMS RGB (hex) | Color          |
|-----------|---------------|---------------|----------------|
| 0         | 0x000         | 0x00          | Negro          |
| 1         | 0x008         | 0x20          | Azul           |
| 2         | 0x00F         | 0x30          | Azul brillante |
| 3         | 0x800         | 0x02          | Rojo           |
| 6         | 0xF00         | 0x03          | Rojo brillante |
| 9         | 0x080         | 0x08          | Verde          |
| 12        | 0x880         | 0x0A          | Amarillo       |
| 15        | 0xFFF         | 0x3F          | Blanco         |

## Adaptación de Resolución

### Escalado Horizontal

CPC Mode 0: 160 píxeles de ancho
SMS: 256 píxeles de ancho

**Opciones:**
1. **Centrar con bordes**: Dejar 48 píxeles de borde a cada lado
2. **Escalar x1.6**: Duplicar algunos píxeles (160 → 256)
3. **Rediseñar**: Adaptar gráficos a 256 píxeles nativos

**Recomendación:** Opción 1 para port rápido, opción 3 para mejor resultado

### Escalado Vertical

CPC: 200 líneas
SMS: 192 líneas

**Solución:** Recortar 8 líneas (4 arriba, 4 abajo) o ajustar scroll

## Sistema de Entrada

### Mapeo de Controles

| CPC (PPI 8255)    | SMS (Puertos)     | Función        |
|-------------------|-------------------|----------------|
| Puerto 0xF5, Bit 0| PORT_A_KEY_UP     | Arriba         |
| Puerto 0xF5, Bit 1| PORT_A_KEY_DOWN   | Abajo          |
| Puerto 0xF5, Bit 2| PORT_A_KEY_LEFT   | Izquierda      |
| Puerto 0xF5, Bit 3| PORT_A_KEY_RIGHT  | Derecha        |
| Puerto 0xF5, Bit 4| PORT_A_KEY_1      | Botón 1 (Fuego)|
| Puerto 0xF5, Bit 5| PORT_A_KEY_2      | Botón 2        |

### Código de Adaptación

**CPC (Z80 Assembly):**
```assembly
LD BC, 0xF500
IN A, (C)
BIT 0, A        ; Test arriba
```

**SMS (DevKitSMS C):**
```c
unsigned int keys = SMS_getKeysStatus();
if (keys & PORT_A_KEY_UP) {
    // Mover arriba
}
```

## Sistema de Colisiones

### CPC: Lectura Directa de VRAM

```assembly
; Leer píxel en (X, Y)
LD HL, 0x4000   ; Base de VRAM
; Calcular offset...
LD A, (HL)      ; Leer píxel
```

### SMS: Función SMS_getTile()

```c
// Obtener tile en posición de mapa
unsigned char tile_x = player_x / 8;
unsigned char tile_y = player_y / 8;
unsigned char tile = SMS_getTile(tile_x, tile_y);

if (tile != 0) {
    // Colisión con tile sólido
}
```

**Diferencia clave:** SMS trabaja con tiles de 8x8, no píxeles individuales

## Limitaciones y Soluciones

### Problema 1: Menos Sprites Simultáneos

**CPC:** 16 sprites de 16x16 = 16 objetos
**SMS:** 64 sprites de 8x8 = 16 objetos compuestos (usando 4 sprites cada uno)

**Solución:** Gestión cuidadosa de sprites, priorizar objetos visibles

### Problema 2: Menos RAM

**CPC:** 128 KB de RAM
**SMS:** 8 KB de RAM

**Solución:**
- Optimizar código
- Usar bancos de ROM para datos estáticos
- Streaming de niveles

### Problema 3: CPU Más Lenta

**CPC:** 4 MHz
**SMS:** 3.58 MHz (~10% más lenta)

**Solución:**
- Optimizar bucles críticos
- Usar tablas precalculadas
- Aprovechar VBlank eficientemente

### Problema 4: Paleta Limitada

**CPC:** 4096 colores
**SMS:** 64 colores

**Solución:**
- Conversión cuidadosa de paleta
- Dithering para gradientes
- Ajuste artístico de colores

## Flujo de Trabajo Recomendado

1. **Análisis:** Extraer y documentar recursos del .cpr
2. **Conversión:** Adaptar gráficos y paletas
3. **Prototipo:** Crear esqueleto funcional en SMS
4. **Port Incremental:** Portar lógica módulo por módulo
5. **Optimización:** Ajustar rendimiento
6. **Testing:** Validar en emulador y hardware real

## Herramientas Útiles

- **Emuladores CPC:** WinAPE, Arnold
- **Emuladores SMS:** Fusion, Meka, Emulicious
- **Análisis:** Hex editor (HxD, 010 Editor)
- **Gráficos:** GIMP, Aseprite
- **Desarrollo SMS:** DevKitSMS, WLA-DX, SDCC

## Referencias

- [DevKitSMS Documentation](https://github.com/sverx/devkitsms)
- [SMS Power! Development](https://www.smspower.org/Development/Index)
- [CPC Wiki](http://www.cpcwiki.eu/)
