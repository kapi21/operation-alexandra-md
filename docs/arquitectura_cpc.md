# Arquitectura de Operation Alexandra (Amstrad CPC 64 KB)

Documentación técnica del juego original para facilitar ports / remakes (SMS, Mega Drive, MSX2, …).

> **Corrección 2026-11-17:** el juego es **CPC clásico 64 KB** (Mode 0), no un título ASIC del CPC Plus. Los sprites son **software** (captura fondo → pintar → restaurar, repartido en IRQs). Una edición `.cpr` Plus puede existir como empaquetado, pero el motor en `operation-alexandra/project/` no usa sprites hardware ASIC. El conteo “~300.000 líneas” de docs antiguas era erróneo.

---

## 📊 Visión General

**Operation Alexandra** es un plataformas/acción en Z80 Assembly para Amstrad CPC (Mode 0), motor *La Hormigonera*.

### Estadísticas del Proyecto

- **Líneas ASM (medidas 2026-11-17):** ~**23.000** en todos los `.asm` (incluye pantallas, stiles, datos y Arkos); lógica jugable aprox. **6–7k** (prota, malos, disparos, colisiones, boss, principal, …)
- **Archivos fuente:** decenas de `.asm` (motor + 51 pantallas + stiles)
- **Sprites binarios:** ~16+ `.bin` en `Alexandre/`
- **Niveles:** 51 pantallas
- **Tiles:** ~228 super-tiles
- **Tamaño cartucho/juego:** 64 KB (muy poco margen antes de Exomizer)
- **Licencia:** GPL v3

---

## 🎮 Sistema de Sprites

### Estructura de Datos (26 bytes)

```assembly
; Estructura de sprite (LONG_SPRITES = 26 bytes)
_ID         EQU 0   ; Identificador único del sprite
_ANCHO      EQU 1   ; Ancho en bytes (6 para protagonista)
_ALTO       EQU 2   ; Alto en píxeles (24 para protagonista)
_X          EQU 3   ; Posición X actual
_ANTX       EQU 4   ; Posición X anterior (para restaurar fondo)
_Y          EQU 5   ; Posición Y actual
_ANTY       EQU 6   ; Posición Y anterior
_DSPR       EQU 7   ; Puntero a datos de sprite (2 bytes)
_SPR        EQU 9   ; Número total de frames de animación
_SPR_A      EQU 10  ; Frame actual de animación
_UPD        EQU 11  ; Puntero a rutina UPDATE (2 bytes)
_BUFF       EQU 13  ; Puntero a buffer de fondo (2 bytes)
_MIRADA     EQU 15  ; Dirección de mirada (0=der, 1=izq)
_IDESP      EQU 16  ; Incremento de desplazamiento
_DESP       EQU 17  ; Desplazamiento actual
_CHECKS     EQU 18  ; Flags de estado (bits)
_ADESP      EQU 19  ; Acumulador de desplazamiento
_ICAD       EQU 20  ; Incremento de cadencia
_CAD        EQU 21  ; Cadencia actual
_DISP       EQU 22  ; Datos de disparo
_TAG        EQU 23  ; Tag adicional (2 bytes)
_VIDAS      EQU 25  ; Vidas (solo protagonista)
```

### Sprites Disponibles

El juego gestiona hasta **6 sprites simultáneos**:
- **SPRITE0:** Protagonista (siempre activo)
- **SPRITE1-5:** Enemigos, proyectiles, objetos

### Funciones Clave de Sprites

#### `Inicializa_Sprite`
Configura un sprite nuevo con todos sus parámetros.

**Entrada:**
- `A`: ID del sprite
- `HL'`: Puntero a rutina UPDATE
- `D'`: Dirección de mirada
- `E'`: Desplazamiento
- `B'`: Cadencia
- `BC`: Posición (Y, X)
- `HL`: Dirección de datos de sprite
- `A'`: Número de sprites
- `D`: Ancho
- `E`: Alto

#### `Siguiente_Sprite`
Avanza al siguiente frame de animación.

```assembly
Siguiente_Sprite
    LD  A,(IX+_SPR_A)
    INC A
    CP  (IX+_SPR)       ; ¿Llegó al último frame?
    JR  C,salir_SS
    JR  Z,salir_SS
    XOR A               ; Volver al frame 0
salir_SS
    LD  (IX+_SPR_A),A
    RET
```

#### `Captura_Fondo_Pantalla`
Guarda el fondo de pantalla antes de dibujar el sprite para poder restaurarlo después.

#### `Imprime_Sprite_Pantalla`
Dibuja el sprite en pantalla usando los datos del frame actual.

#### `Imprime_Buffer_Pantalla`
Restaura el fondo guardado previamente.

---

## 🎯 Sistema de Colisiones

### Tipos de Durezas (2 bits por tile)

```assembly
BIT_VACIO   EQU %00     ; Sin colisión (aire)
BIT_TOTAL   EQU %01     ; Dureza total (sólido)
BIT_MATAN   EQU %10     ; Dureza que mata (pinchos, lava)
BIT_OBJETO  EQU %11     ; Objeto coleccionable
```

### Constantes de Durezas

```assembly
DUREZAS_TOTAL   EQU 137     ; Tiles 0-137 son sólidos
DUREZAS_MATAN   EQU 132     ; Tiles 0-132 matan al contacto
```

### Funciones de Detección

#### `Puedo_Ir_a_Derecha`
Verifica si el sprite puede moverse A píxeles a la derecha.

**Entrada:**
- `IX`: Puntero al sprite
- `A`: Píxeles de desplazamiento

**Salida:**
- `Z`: Puede moverse
- `NZ`: No puede moverse
- `A`: Primera dureza encontrada

**Algoritmo:**
1. Calcula la posición X destino
2. Verifica que no salga del mapa (ANCHO_MAPA_BYTES)
3. Divide por 8 para obtener tile X
4. Comprueba 3-4 tiles verticales (según altura del sprite)
5. Lee dureza de cada tile con `Lee_Durezas_Div`
6. Retorna primera dureza encontrada

#### `Puedo_Ir_a_Izquierda`
Similar a derecha, pero verifica movimiento hacia la izquierda.

#### `Puedo_Ir_a_Abajo`
Verifica movimiento vertical hacia abajo (gravedad, caída).

```assembly
Puedo_Ir_a_Abajo
    ADD A,(IX+_Y)
    ADD A,24            ; Altura del protagonista
    CP  ALTO_MAPA_PX+1
    RET NC              ; Fuera de pantalla
    LD  B,A
    DEC B
    SRL B
    SRL B
    SRL B               ; B = Y/8 (tile Y)
    LD  C,(IX+_X)
    INC C               ; Ajuste de bounding box
    LD  A,4             ; 4 tiles horizontales a comprobar
otro_PIAAb
    EX  AF,AF'
    PUSH BC
    SRL C
    CALL Lee_Durezas_Div
    POP BC
    OR  A
    JR  NZ,salir_PIADI  ; Encontró dureza
    INC C
    EX  AF,AF'
    DEC A
    JR  NZ,otro_PIAAb
    SCF                 ; Puede moverse
    RET
```

#### `Puedo_Ir_a_Arriba`
Verifica movimiento vertical hacia arriba (salto).

### Colisiones entre Sprites

#### `rectangles_collide`
Detecta colisión entre dos rectángulos (sprites).

**Entrada:**
- `IX`: Sprite A
- `IY`: Sprite B

**Salida:**
- `C`: Hay colisión
- `NC`: No hay colisión

**Algoritmo (AABB - Axis-Aligned Bounding Box):**
```
aRight = aLeft + aWidth
bRight = bLeft + bWidth
aTop = aBottom + aHeight
bTop = bBottom + bHeight

Colisión si:
  bLeft < aRight AND
  aLeft < bRight AND
  bBottom < aTop AND
  aBottom < bTop
```

#### `choque_malos`
Verifica colisión del protagonista con todos los enemigos activos (SPRITE1-5).

#### `choque_disparos`
Verifica colisión del protagonista con disparos enemigos (DISPARO2-4).

---

## 🏃 Estados del Protagonista

### Máquina de Estados (8 estados)

```assembly
ESTADO_REPOSAR      EQU 0   ; En reposo, esperando input
ESTADO_ANDAR        EQU 1   ; Caminando
ESTADO_SALTAR       EQU 2   ; Saltando
ESTADO_CAER         EQU 3   ; Cayendo
ESTADO_ATERRIZAR    EQU 4   ; Aterrizando
ESTADO_AGACHAR      EQU 5   ; Agachado
ESTADO_DISPARAR     EQU 6   ; Disparando
ESTADO_RESPINGO     EQU 7   ; Muriendo (respingo)
```

### Flags de Control (CHECK)

```assembly
CHECK_MUERTE        EQU 0   ; Bit 0: Ha chocado con dureza que mata
CHECK_CAMBIO        EQU 1   ; Bit 1: Cambiando de pantalla
CHECK_PATH          EQU 2   ; Bit 2: Siguiendo un camino (salto/caída)
CHECK_MUERTE_DESDE  EQU 3   ; Bit 3: Muerte desde otro objeto
CHECK_INVULNERABLE  EQU 4   ; Bit 4: Invulnerable temporal
CHECK_SOBRE_MALO    EQU 5   ; Bit 5: Sobre un enemigo
```

### Rutina Principal: `Update_Prota`

```assembly
Update_Prota
    ; 1. Decrementar cadencia de disparo
    LD  A,(Cadencia_Disparo)
    OR  A
    JR  Z,no_hay_cadencia_UP
    DEC A
    LD  (Cadencia_Disparo),A
no_hay_cadencia_UP
    
    ; 2. Verificar estado actual
    LD  A,(SPRITE0_ESTADOS)
    
    ; 3. Prioridad: ¿Está muriendo?
    BIT ESTADO_RESPINGO,A
    JP  NZ,Prota_muriendo_UP
    
    ; 4. ¿Chocó con algo que mata?
    BIT CHECK_MUERTE,(IX+_CHECKS)
    JP  NZ,inicio_morir_Prota
    
    ; 5. Despachar según estado activo
    BIT ESTADO_REPOSAR,A
    JP  NZ,Prota_reposando_UP
    BIT ESTADO_SALTAR,A
    JP  NZ,Prota_saltando_UP
    BIT ESTADO_CAER,A
    JP  NZ,Prota_cayendo_UP
    BIT ESTADO_ANDAR,A
    JP  NZ,Prota_andando_UP
    BIT ESTADO_ATERRIZAR,A
    JP  NZ,Prota_aterrizando_UP
    BIT ESTADO_AGACHAR,A
    JP  Prota_agachando_UP
```

### Transiciones de Estado

```
REPOSAR ──┬─→ ANDAR (←/→ presionado)
          ├─→ SALTAR (↑ presionado)
          ├─→ AGACHAR (↓ presionado)
          ├─→ DISPARAR (Fuego presionado)
          └─→ CAER (no hay suelo debajo)

ANDAR ────┬─→ REPOSAR (ninguna tecla presionada)
          ├─→ SALTAR (↑ presionado)
          ├─→ AGACHAR (↓ presionado)
          ├─→ DISPARAR (Fuego presionado)
          └─→ CAER (no hay suelo debajo)

SALTAR ───┬─→ CAER (fin del camino de salto)
          ├─→ ATERRIZAR (toca suelo)
          └─→ DISPARAR (Fuego presionado)

CAER ─────┬─→ ATERRIZAR (toca suelo)
          └─→ DISPARAR (Fuego presionado)

ATERRIZAR → REPOSAR (fin de animación)

AGACHAR ──┬─→ REPOSAR (↓ soltado)
          ├─→ SALTAR (↑ presionado)
          └─→ DISPARAR (Fuego presionado)

DISPARAR ─→ REPOSAR (Fuego soltado)

RESPINGO ─→ CAER (fin del camino de respingo)
```

### Sistema de Caminos (PATH)

Para saltos y caídas, el juego usa un sistema de "caminos" predefinidos:

```assembly
; Camino de salto (ejemplo simplificado)
PATH_SALTO:
    DB -4, -4, -3, -3, -2, -2, -1, -1  ; Subida
    DB  0,  0,  0,  0                   ; Cima
    DB  1,  1,  2,  2,  3,  3,  4,  4  ; Bajada
    DB 255                              ; Fin de camino

; Función haz_camino
haz_camino
    LD  HL,(SPRITE0_PATH)
    LD  A,(HL)
    CP  255                 ; ¿Fin de camino?
    JR  Z,fin_camino
    ADD A,(IX+_Y)           ; Aplicar desplazamiento Y
    LD  (IX+_Y),A
    INC HL
    LD  (SPRITE0_PATH),HL
    SET CHECK_PATH,(IX+_CHECKS)
    RET
fin_camino
    RES CHECK_PATH,(IX+_CHECKS)
    RET
```

---

## 👾 Sistema de Enemigos

### Tipos de Enemigos (6 tipos)

| ID | Nombre | Comportamiento | Sprite | Tamaño |
|----|--------|----------------|--------|--------|
| 1  | Babosa | Patrullaje horizontal | `babosa.bin` | 64 bytes |
| 2  | Almeja | Abre/cierra periódicamente | `almeja.bin` | 256 bytes |
| 3  | Pulpo  | Movimiento vertical | `pulpo-*.bin` | 384 bytes |
| 4  | Planta | Disparo periódico | `planta.bin` | 256 bytes |
| 5  | Torreta | Rotación y disparo | `torreta.bin` | 192 bytes |
| 6  | Rana   | Saltos parabólicos | `rana.bin` | 128 bytes |

### Flags de Enemigos

```assembly
CHECK_MUERE     EQU 5   ; Bit 5: Enemigo muriendo
CHECK_ABIERTO   EQU 1   ; Bit 1: Almeja abierta
CHECK_NIVEL     EQU 4   ; Bit 4: Nivel de dificultad
CHECK_DISPARA   EQU 5   ; Bit 5: Puede disparar
CHECK_MATA      EQU 6   ; Bit 6: Mata al contacto
```

---

## 🗺️ Sistema de Niveles

### Estructura de Pantalla

```assembly
NUMERO_PANTALLAS    EQU 51      ; 51 niveles
ALTO_MAPA_TILES     EQU 25      ; 25 tiles de alto
ANCHO_MAPA_TILES    EQU 40      ; 40 tiles de ancho
ALTO_MAPA_PX        EQU 200     ; 200 píxeles
ANCHO_MAPA_PX       EQU 160     ; 160 píxeles (Mode 0)
```

### Datos de Pantalla

Cada pantalla contiene:
- **Mapa de tiles:** 25×40 tiles (1000 tiles)
- **Tabla de durezas:** 2 bits por tile (250 bytes)
- **Conexiones:** 4 bytes (arriba, abajo, izquierda, derecha)
- **Enemigos:** Posiciones y tipos
- **Objetos:** Llaves, puertas, coleccionables

### Super-Tiles

```assembly
NUMERO_STILES   EQU 228     ; 228 super-tiles diferentes
```

Un super-tile es un bloque de 2×2 tiles (16×16 píxeles) que se repite en el mapa.

---

## 🎨 Sistema Gráfico

### Mode 0 del CPC

- **Resolución:** 160×200 píxeles (píxel anamórfico ~2:1 → aspecto ~320×200 “lógico”)
- **Colores:** 16 simultáneos (Gate Array / tintas hardware)
- **Codificación:** 2 píxeles por byte
- **Sprites:** software (no ASIC); tamaños variables (p. ej. prota 12×24, enemigos hasta 16×16)

### Formato de Sprites .bin

Los archivos .bin contienen datos crudos de sprites en Mode 0:
- Cada byte = 2 píxeles (4 bits cada uno)
- Sprites de 16×16 = 128 bytes (16 líneas × 8 bytes/línea)
- Sprites de 8×8 = 32 bytes (8 líneas × 4 bytes/línea)

---

## 🎵 Sistema de Sonido

### Efectos de Sonido (FX)

```assembly
FX_disparo_prota    EQU 0
FX_salto            EQU 1
FX_aterrizaje       EQU 2
FX_exp_pequena      EQU 3
FX_exp_grande       EQU 4
FX_disp_artefacto   EQU 5
FX_disp_biologico   EQU 6
FX_imp_art_cerrado  EQU 7
FX_imp_art_abierto  EQU 8
FX_imp_biologico    EQU 9
FX_imp_disp_prota   EQU 10
FX_imp_enem_prota   EQU 11
FX_abre_puerta      EQU 12
FX_coger_objeto     EQU 13
FX_usar_objeto      EQU 14
FX_menu_esc         EQU 15
FX_menu_opcion      EQU 16
FX_texto            EQU 17
FX_press_fire       EQU 18
FX_disparo_prota_l  EQU 19
```

### Reproductor de Música

Usa **Arkos Tracker Player** para reproducir música en formato AKS.

---

## 🎮 Sistema de Entrada

### Puertos del PPI 8255

```assembly
PPI_A       EQU 0xF400      ; Puerto A (teclado líneas 0-7)
PPI_C       EQU 0xF600      ; Puerto C (control)
PPI_CONTROL EQU 0xF700      ; Registro de control
```

### Mapeo de Teclas/Joystick

```assembly
JOY_UP      EQU 0   ; Bit 0: Arriba
JOY_DOWN    EQU 1   ; Bit 1: Abajo
JOY_LEFT    EQU 2   ; Bit 2: Izquierda
JOY_RIGHT   EQU 3   ; Bit 3: Derecha
JOY_FIRE1   EQU 4   ; Bit 4: Botón 1
JOY_FIRE2   EQU 5   ; Bit 5: Botón 2
KEY_F2      EQU 6   ; Bit 6: F2
KEY_ESCAPE  EQU 7   ; Bit 7: ESC
```

---

## 🔄 Sistema de Interrupciones

El juego usa un sistema de interrupciones para gestionar el renderizado:

```assembly
BIT_cfp     EQU %00000100   ; Captura Fondo Pantalla
BIT_UPD     EQU %00001000   ; UPDATE (lógica)
BIT_isp     EQU %00000001   ; Imprime Sprite Pantalla
BIT_ibp     EQU %00000010   ; Imprime Buffer Pantalla

MAX_INT     EQU 3           ; Máximo 3 sprites por interrupción
```

### Tabla de Interrupciones

Cada sprite tiene una entrada en `Tabla_INT` que indica qué operaciones realizar en la siguiente interrupción.

---

## 📊 Resumen de Constantes Clave

```assembly
; Juego
GRAVEDAD                EQU 8
INTERVALO_DISPARO       EQU 12
INTERVALO_INVULNERABLE  EQU 60
NUMERO_SPRITES          EQU 6
NUMERO_OBJETOS          EQU 20

; Pantallas
PANTALLA_MENU           EQU 0
PANTALLA_INICIO         EQU 18
PANTALLA_INTRO          EQU 1
PANTALLA_BOSS           EQU 41
PANTALLA_FIN            EQU 50

; Puntuación
PUNTOS_BABOSA           EQU 1
PUNTOS_ALMEJA           EQU 4
PUNTOS_PULPO            EQU 5
PUNTOS_TORRETA          EQU 10
PUNTOS_PLANTA           EQU 3
PUNTOS_BOSS             EQU 50
```

---

## 🔗 Referencias

- Código fuente: `operation-alexandra/project/`
- Sprites binarios: `operation-alexandra/project/Alexandre/`
- Constantes: `H Constantes.asm`
- Sprites: `H Sprites.asm`
- Colisiones: `H Colisiones.asm`
- Protagonista: `H Prota vs 2.asm`
- Enemigos: `H Malos.asm`
