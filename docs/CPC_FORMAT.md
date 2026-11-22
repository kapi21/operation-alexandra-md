# Formato de Archivos .CPR (Amstrad CPC Plus Cartridge)

> **Nota 2026-11-17:** el **código fuente** de Operation Alexandra en este repo es un juego **CPC 64 KB** (no depende del ASIC). Un `.cpr` Plus es empaquetado/cartucho distinto; este documento describe el formato CPR, no la arquitectura del motor.

## Introducción

Los archivos `.cpr` son imágenes de cartuchos para el Amstrad CPC Plus. Estos cartuchos contienen el código del juego, gráficos y datos organizados en bancos de memoria.

## Estructura General

```
+------------------+
| Cabecera         | Variable (típicamente 128-256 bytes)
+------------------+
| Banco 0 (16KB)   | 0x0000 - 0x3FFF
+------------------+
| Banco 1 (16KB)   | 0x4000 - 0x7FFF
+------------------+
| Banco 2 (16KB)   | 0x8000 - 0xBFFF
+------------------+
| Banco 3 (16KB)   | 0xC000 - 0xFFFF
+------------------+
| ...              | Bancos adicionales
+------------------+
```

## Cabecera del Cartucho

La cabecera puede variar según el tipo de cartucho, pero típicamente contiene:

- **Firma**: Identificador del formato (puede ser "RIFF" u otro)
- **Tamaño**: Tamaño total del archivo
- **Punteros**: Direcciones de inicio de cada banco
- **Metadatos**: Información del juego (título, versión, etc.)

## Organización de Memoria

### Bancos de 16KB

El CPC Plus organiza la memoria en bancos de 16KB que pueden mapearse en diferentes regiones:

- **0x0000-0x3FFF**: ROM del sistema / Banco 0
- **0x4000-0x7FFF**: Banco 1 (típicamente gráficos)
- **0x8000-0xBFFF**: Banco 2 (código del juego)
- **0xC000-0xFFFF**: Banco 3 (RAM / datos)

### Sprites Hardware del CPC Plus

El CPC Plus incluye soporte para sprites hardware (16 sprites simultáneos):

**Características:**
- Tamaño: 16x16 píxeles
- Formato: Mode 0 (2 píxeles por byte)
- Paleta: 16 colores de 4096 posibles
- Ubicación: Tabla de sprites en memoria dedicada

**Estructura de Datos de Sprite:**

```
Offset  | Tamaño | Descripción
--------|--------|----------------------------------
0x00    | 2      | Coordenada X (12 bits)
0x02    | 1      | Coordenada Y (8 bits)
0x03    | 1      | Número de sprite (índice a gráficos)
0x04    | 128    | Datos del sprite (16x16 en Mode 0)
```

## Mode 0 del CPC

El Mode 0 es el modo gráfico de mayor resolución de color del CPC:

- **Resolución**: 160x200 píxeles
- **Colores**: 16 simultáneos de una paleta de 4096
- **Codificación**: 2 píxeles por byte

### Decodificación de Píxeles en Mode 0

Cada byte contiene 2 píxeles de 4 bits cada uno:

```
Byte: 0xAB
  Píxel 1: A (bits 7-4) = índice de color 0-15
  Píxel 2: B (bits 3-0) = índice de color 0-15
```

**Ejemplo:**
```
Byte: 0x3C
  Píxel 1: 0x3 (color 3 de la paleta)
  Píxel 2: 0xC (color 12 de la paleta)
```

## Paleta de Colores

El CPC Plus usa una paleta de 12-bit RGB (4096 colores):

```
Formato: 0000BBBBGGGGRRRR
  R: 4 bits de rojo
  G: 4 bits de verde
  B: 4 bits de azul
```

**Paleta estándar del CPC (16 colores):**

| Índice | Color              | RGB (12-bit) | RGB (8-bit)    |
|--------|--------------------|--------------|----------------|
| 0      | Negro              | 0x000        | (0, 0, 0)      |
| 1      | Azul               | 0x008        | (0, 0, 128)    |
| 2      | Azul brillante     | 0x00F        | (0, 0, 255)    |
| 3      | Rojo               | 0x800        | (128, 0, 0)    |
| 4      | Magenta            | 0x808        | (128, 0, 128)  |
| 5      | Malva              | 0x80F        | (128, 0, 255)  |
| 6      | Rojo brillante     | 0xF00        | (255, 0, 0)    |
| 7      | Rosa               | 0xF08        | (255, 0, 128)  |
| 8      | Magenta brillante  | 0xF0F        | (255, 0, 255)  |
| 9      | Verde              | 0x080        | (0, 128, 0)    |
| 10     | Cian               | 0x088        | (0, 128, 128)  |
| 11     | Azul cielo         | 0x08F        | (0, 128, 255)  |
| 12     | Amarillo           | 0x880        | (128, 128, 0)  |
| 13     | Blanco             | 0x888        | (128, 128, 128)|
| 14     | Azul pastel        | 0x88F        | (128, 128, 255)|
| 15     | Blanco brillante   | 0xFFF        | (255, 255, 255)|

## Rutinas de Entrada (PPI 8255)

El CPC usa el chip PPI 8255 para gestionar entrada/salida:

**Puertos:**
- **0xF4xx**: Puerto A (teclado, líneas 0-7)
- **0xF5xx**: Puerto B (teclado, líneas 8-9 + joystick)
- **0xF6xx**: Puerto C (control)

**Lectura de Joystick:**
```assembly
; Leer joystick en puerto B
LD BC, 0xF500
IN A, (C)
; Bits:
;   Bit 0: Arriba
;   Bit 1: Abajo
;   Bit 2: Izquierda
;   Bit 3: Derecha
;   Bit 4: Fuego 1
;   Bit 5: Fuego 2
```

## Localización de Datos en .CPR

### Heurísticas para Encontrar Sprites

1. **Buscar patrones repetitivos**: Los sprites suelen tener bloques de 128 bytes (16x16 en Mode 0)
2. **Variedad de bytes**: Datos gráficos tienen valores variados (no todo 0x00 o 0xFF)
3. **Alineación**: Sprites suelen estar alineados a múltiplos de 16 o 256 bytes
4. **Ubicación típica**: Banco 1 (0x4000-0x7FFF) suele contener gráficos

### Ejemplo de Búsqueda

```python
# Buscar bloques de 128 bytes con variedad de datos
for offset in range(0x4000, 0x8000, 16):
    block = data[offset:offset+128]
    unique_bytes = len(set(block))
    
    if 4 < unique_bytes < 100:
        # Posible sprite encontrado
        print(f"Candidato en 0x{offset:04X}")
```

## Referencias

- [Amstrad CPC Plus Hardware Manual](http://www.cpcwiki.eu/index.php/Plus)
- [CPC Mode 0 Graphics](http://www.cpcwiki.eu/index.php/Video_modes)
- [Sprite Hardware Documentation](http://www.cpcwiki.eu/index.php/ASIC)
