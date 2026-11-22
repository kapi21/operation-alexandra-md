# Plan de Implementación: Remapeo y Consolidación Automática de Tiles de Fondo

Tras analizar los datos reales, identificamos que el mapa de nivel (Pantalla 18) utiliza tiles de ambos tilesets a lo largo de todo el rango de índices `0..255` (incluyendo tiles del final como el `218..255` en el Tileset 1).

## El Problema del Límite de 9 bits en VRAM

En la Sega Master System, el índice de tile direccionable en la nametable del fondo es de **9 bits (0 a 511)**.
* Si direccionamos tiles del Tileset 1 usando `384 + tile_idx` con `tile_idx >= 128` (por ejemplo, `218`), el valor resultante (`384 + 218 = 602`) excede `511`. 
* La consola trunca el índice a 9 bits (`602 & 511 = 90`), provocando que se dibuje un gráfico totalmente incorrecto (los glitches en el centro y fondo de las columnas azules).

## La Solución: Consolidación Automática en Python

Dado que en toda la Pantalla 18 solo se usan **80 tiles únicos** en total entre ambos tilesets, realizaremos una consolidación automática en tiempo de compilación:

1. **Unificación en [build_map.py](file:///c:/@MIS%20PROYECTOS/OPA_SMS/tools/build_map.py)**:
   - Modificaremos el script para que decodifique `tileset0.bin` y `tileset1.bin` (con los píxeles de 4x8 estirados horizontalmente a 8x8).
   - Analizará las referencias a tiles del mapa `(tileset_idx, tile_val)`.
   - Creará una tabla de remapeo dinámico: el tile vacío será el `0`, y cada par único usado se asignará a un nuevo ID de VRAM consecutivo a partir de `256`.
   - Generará la matriz del mapa `map_pantalla18` usando los nuevos índices consolidados (todos menores que `336`, por lo que caben holgadamente dentro de los 9 bits).
   - Generará un único array de gráficos en [assets_maps.c](file:///c:/@MIS%20PROYECTOS/OPA_SMS/src/assets_maps.c) que contenga únicamente los datos de los 80 tiles de fondo realmente utilizados en ese orden.

2. **Carga en [main_opa.c](file:///c:/@MIS%20PROYECTOS/OPA_SMS/src/main_opa.c)**:
   - Cargar el único bloque gráfico unificado de fondo directamente en la posición `256`:
     ```c
     SMS_loadTiles(assets_maps_tiles, 256, assets_maps_tiles_size);
     ```

## Cambios Propuestos

---

### [Herramientas de Compilación]

#### [MODIFY] [build_map.py](file:///c:/@MIS%20PROYECTOS/OPA_SMS/tools/build_map.py)
* Cargar y decodificar los dos archivos binarios de los tilesets (`tileset0.bin` y `tileset1.bin`).
* Implementar el algoritmo de mapeado único consolidando los pares `(tileset, tile_val)` a partir de `256`.
* Modificar la salida de `assets_maps.c` para contener un único array consolidado `assets_maps_tiles`.
* Modificar la salida de `assets_maps.h` para exponer este array unificado.

---

### [Motor de Juego]

#### [MODIFY] [main_opa.c](file:///c:/@MIS%20PROYECTOS/OPA_SMS/src/main_opa.c)
* Cambiar los `#include` y cabeceras para usar el nuevo formato unificado de assets de mapa.
* Cambiar las líneas de carga de tilesets por:
  ```c
  // Cargar el tileset consolidado del mapa de fondo en la posición 256
  SMS_loadTiles(assets_maps_tiles, 256, assets_maps_tiles_size);
  ```

## Plan de Verificación

### Automated Tests
* Ejecutar `python tools/build_map.py` para generar mapa y assets consolidados.
* Compilar ejecutando `build_test.bat`.

### Manual Verification
* Ejecutar en el emulador y comprobar que el escenario del nivel se ve perfectamente detallado e identificable (vías de metal, plataformas, tuberías, etc.) sin glitches verticales ni patrones de ruido de colores.
