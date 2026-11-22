# Handoff — Operation Alexandra (CPC → Master System)

> **Inicio rápido en otra sesión:** [continuar.md](continuar.md) · **Índice:** [README.md](README.md) · **Tareas:** [task.md](task.md)  
> **Dirección del proyecto (nov 2026):** [ideas-escena-retro.md](ideas-escena-retro.md) — rewrite SMS en C **pausado**; consola preferida **Mega Drive**; alt. max-reuso ASM = MSX2. Ver también [HANDOFF.md](../HANDOFF.md).

**Fecha:** 25 mayo 2026 (prototipo) · **Actualizado:** 17 nov 2026 (valoración MD + correcciones CPC)  
**Estado:** prototipo jugable en pantalla 18 (mapa + Alexandra + scroll suave); **no** continuar el rewrite completo en C para SMS  
**ROM de prueba:** `bin/test.sms` (~10 KB / 32 KB, ~31%)

---

## 1. Resumen para quien continúe

Port experimental del juego *Operation Alexandra* (Amstrad **CPC 64 KB** Mode 0, sprites software) a Sega Master System con **DevKitSMS** (Z80 C + SMSlib). La fase alcanzada demuestra:

- Un nivel completo de fondo (pantalla 18) con tiles consolidados y colores de `PALETA0`.
- Alexandra animada (12 frames × 2 direcciones con espejado en VRAM).
- Scroll horizontal **suave a nivel de píxel** (registro `ScrollX` del VDP + nametable circular).
- Paleta de sprites derivada de **`TINTAS_JUEGO`** del CPC, con un ajuste manual en el tono de piel.

No hay aún: resto de pantallas, cambio de sala, colisiones, enemigos, HUD, sonido ni lógica de juego del original.

---

## 2. Qué está hecho

| Área | Estado | Notas |
|------|--------|-------|
| Mapa pantalla 18 | ✅ | `tools/build_map.py` → `map_data.c`, `assets_maps.c` |
| Tilesets fondo | ✅ | 79 tiles únicos consolidados en VRAM desde índice 256 |
| Aspecto 4×8 → 8×8 | ✅ | Duplicación horizontal de píxeles en el conversor |
| Paleta fondo | ✅ | `palette_bg` desde `PALETA0` (`H Data.asm`) |
| Paleta héroe | ✅ | `palette_hero` desde `TINTAS_JUEGO` (`H Bloques1KB.asm`) |
| Sprite Alexandra | ✅ | `generate_alexandra_v2.py` → `assets_alexandra.c` |
| Scroll / cámara | ✅ | Nametable circular + `SMS_setBGScrollX` |
| Build | ✅ | `build_test.bat` compila y lanza emulador |
| Enemigos de prueba | ❌ eliminados | Solo mapa + héroe en la ROM actual |

---

## 3. Archivos clave

### Motor (C)
| Archivo | Rol |
|---------|-----|
| `src/main_opa.c` | Bucle principal: input, cámara, scroll, sprites, VBlank |
| `src/assets_alexandra.c/.h` | Tiles del héroe + `palette_hero` |
| `src/assets_maps.c/.h` | Tileset de fondo consolidado (pantalla 18) |
| `src/map_data.c/.h` | Matriz `map_pantalla18[24×40]` con índices VRAM |
| `src/palette_bg.c/.h` | Paleta de fondo (`PALETA0`) |

### Herramientas (Python)
| Script | Rol |
|--------|-----|
| `tools/build_map.py` | Mapa + consolidación de tiles de fondo |
| `tools/generate_alexandra_v2.py` | Sprites Alexandra (sup + inf, Mode 0) |
| `tools/gen_sprite_palette.py` | CPC hardware → SMS; imprime `palette_hero` / `palette_bg` |
| `tools/map_pal.py` | Genera `palette_bg.c` desde ASM |

### Fuente original (referencia)
| Ruta | Contenido útil |
|------|----------------|
| `operation-alexandra/project/H Bloques1KB.asm` | `TINTAS_JUEGO` (paleta sprites en juego) |
| `operation-alexandra/project/H Data.asm` | `PALETA0`–`PALETA7`, tintas alternativas |
| `operation-alexandra/project/H Binarios.asm` | `INCBIN` tiles/sprites (`Alexandre/*.bin`) |
| `operation-alexandra/project/vs 1/pantallas/pantalla18.asm` | Layout de la pantalla 18 |
| `operation-alexandra/project/Alexandre/hero-sup-izq.bin` | Parte superior del héroe |
| `operation-alexandra/project/Alexandre/hero-inf-der.bin` | Parte inferior del héroe |

### Documentación relacionada
- `docs/CONVERSION_NOTES.md` — diferencias CPC/SMS y algoritmos de color
- `docs/CPC_FORMAT.md` — formatos gráficos CPC
- `docs/implementation_plan.md` — plan de consolidación VRAM (9 bits)
- `docs/task.md` — checklist (parcialmente desactualizado; usar este handoff como fuente de verdad)

### Previews generados (diagnóstico paletas)
- `docs/alexandra_cpc_preview.png` — sprite con colores CPC reales
- `docs/compare_cpc_sms.png` — CPC vs SMS (frame reposo)
- `docs/compare_3way.png` — CPC / SMS antes / SMS piel cálida

---

## 4. Decisiones técnicas importantes

### 4.1 Límite de 9 bits en la nametable (tiles de fondo)

La SMS solo direcciona índices 0–511 en el plano de fondo. Cargar tileset0 (256) + tileset1 (256) en secuencia hacía que referencias como `384 + 218` se truncaran y mostraran gráficos incorrectos.

**Solución:** `build_map.py` escanea tiles únicos usados en pantalla 18 (~79), genera un array consolidado y remapea `map_pantalla18` a índices `256…334`.

### 4.2 Tileset en sección 3 del mapa CPC

En `H Pantallas-Tiles.asm`, los tiles sueltos de la sección 3 usan siempre `JUEGO_TILES_1` → **tileset0**. El conversor debe usar `ts = 0` siempre ahí (no `tile_val >= 128`).

### 4.3 Scroll suave (`main_opa.c`)

- Mapa: **40×24** tiles; ventana visible: **32×24**.
- `scroll_px = clamp(player_x - 120, 0, 64)` — máximo 8 tiles de desplazamiento.
- Nametable de 32 columnas como **buffer circular**: al cruzar un límite de tile (`scroll_px >> 3`), se actualiza **una sola columna** en VBlank con `SMS_loadTileMapColumn`.
- Desplazamiento fino: `SMS_setBGScrollX((unsigned char)(256 - scroll_px))`.
- Sin `% 32` en runtime (usa `& 31`) para evitar conflicto de linker con `divunsigned` de SDCC vs SMSlib.

### 4.4 Sprites Alexandra en VRAM

- Tiles normales: posición **10** (derecha).
- Tiles espejados: posición **106** (`load_mirrored_tiles`, 96 tiles).
- Meta-sprite: **16×32 px** = 8 tiles 8×8 por frame; frames 0–3 caminar, frame 1 reposo.

### 4.5 Conversión de paletas CPC → SMS

Los bytes del CPC (p. ej. `#5C`) son **valores de tinta del GateArray**, no RGB directo. Tabla en `tools/gen_sprite_palette.py` (`CPC_HW`: 27 entradas `0x40`–`0x5F`).

Cuantización SMS: RGB 0/128/255 → 2 bits/canal (`--BBGGRR`). Los valores “medios” del CPC (128) suben a nivel SMS 2 (170), lo que en LCD puede verse más frío que en un CRT del CPC.

---

## 5. Paletas (estado actual)

### Fondo — `palette_bg` (`PALETA0`, pantalla 18)

Generada con `tools/map_pal.py` / verificada con `gen_sprite_palette.py`. Cargada con `SMS_loadBGPalette(palette_bg)`.

Otras pantallas del juego usan `PALETA1`…`PALETA7` y tintas de efecto (`TINTAS_PENUMBRA`, nieve, etc.); aún no implementado por pantalla.

### Sprites — `palette_hero` (`TINTAS_JUEGO`)

Fuente en `H Bloques1KB.asm`:

```asm
TINTAS_JUEGO
  DB  #4f,#54,#44,#55,#5c,#5d,#56,#4c,#46,#5e,#40,#5f,#4e,#47,#4a,#4b
```

Índice 0 del juego CPC = verde brillante (`0x4F`) → en SMS se fuerza a **transparente** (`0x00`).

#### Análisis del sprite Alexandra (frame reposo, cabeza)

Los índices de tinta **no** usan ink 13 (Rosa/Carne) en ningún píxel del `.bin`:

| Uso visual | Ink | HW CPC | SMS actual | Comentario |
|------------|-----|--------|------------|------------|
| Piel | 9 | `0x5E` Amarillo (128,128,0) | `0x0B` naranja (255,170,0) | **Ajuste manual** para aproximar tono cálido de CRT; no es conversión estricta |
| Ojo | 3 | `0x55` Azul brillante | `0x30` (0,0,255) | Fiel al hardware; en paleta antigua errónea era rojo/negro |
| Casco / uniforme | 2,6,8,11… | Varios | Según tabla | Coherente con CPC |

Si se quiere fidelidad estricta al hardware: ink 9 = `0x0A` (170,170,0). Si se prefiere ojo menos saturado: probar ink 3 = `0x20` (0,0,170).

Regenerar salida de paletas en consola:

```powershell
python tools/gen_sprite_palette.py
```

---

## 6. Bugs resueltos (histórico)

1. **Glitches en vigas/suelo** — tileset incorrecto en sección 3 del mapa → `ts = 0` en `build_map.py`.
2. **Colores de fondo erróneos** — se cargaba `palette_hero` como fondo → `palette_bg` separada.
3. **Tirones / arrastre del mapa** — redibujado completo o solo columnas mal sincronizadas → nametable circular + `ScrollX`.
4. **Parpadeo** — `SMS_displayOff/On` en scroll → eliminado; todo en VBlank.
5. **Error de linker `divunsigned`** — `% 32` en `unsigned char` → `& 31`.
6. **Paleta héroe inventada** — sustituida por `TINTAS_JUEGO` + script documentado.

---

## 7. Pendiente y riesgos

### Corto plazo (validación)
- [ ] Confirmar en hardware/emulador real que piel (`0x0B`) y ojo (`0x30`) son aceptables.
- [ ] Revisar si pantalla 18 debe usar otra `PALETA1..7` en algún tramo (efectos del CPC).

### Medio plazo (contenido)
- [ ] Extender `build_map.py` a las **51 pantallas** (misma pipeline: parse ASM → consolidar tiles → `map_data` + assets).
- [ ] Sistema de **transición entre pantallas** (datos de navegación en cada `PANTALLA_xx` del ASM).
- [ ] **Colisiones** con mapa y objetos (revisar `H Colisiones.asm`, tiles sólidos).
- [ ] Cargar **paleta por pantalla** (`PALETA0`–`7`, penumbra, nieve).

### Largo plazo (juego)
- [ ] Enemigos y disparos (conversión con `TINTAS_JUEGO` / variantes `TINTAS_JUEGO3/4`).
- [ ] HUD, vidas, objetos, puertas.
- [ ] Música (`ER-Menu.bin`, `ER-ingame.bin` en `H Binarios.asm`).
- [ ] Optimización ROM/RAM (8 KB RAM SMS vs 128 KB CPC).

### Riesgos técnicos
- Cada pantalla puede necesitar **su propio tileset consolidado** o un tileset global con límite 512 índices de fondo.
- Más sprites en pantalla → límite 64 sprites SMS y tiempo de VBlank.
- Ajustes de paleta “a ojo” (piel) no escalan automáticamente a enemigos; conviene política clara (estricto vs. compensación CRT).

---

## 8. Próximos pasos recomendados (orden)

1. **Cerrar validación visual** de Alexandra (piel/ojos) y congelar criterio de conversión de color.
2. **Generalizar `build_map.py`** para exportar todas las pantallas o un subconjunto piloto (p. ej. 17–21).
3. **Transiciones**: leer bytes de navegación `%00000001` etc. y cambiar `map_data` + paleta al cruzar borde.
4. **Colisiones básicas** con máscara de tiles sólidos antes de enemigos.

---

## 9. Compilar y regenerar assets

### Compilar y ejecutar

```powershell
cd "c:\@MIS PROYECTOS\OPA_SMS"
.\build_test.bat
```

Salida: `bin/test.sms`.

### Regenerar mapa pantalla 18

```powershell
python tools/build_map.py
```

Luego recompilar con `build_test.bat`.

### Regenerar sprites Alexandra

```powershell
python tools/generate_alexandra_v2.py
```

Revisar rutas en el `__main__` del script (pueden apuntar a `d:\@MIS PROYECTOS\OPA_SMS`; ajustar si falla).

### Regenerar paleta de fondo

```powershell
python tools/map_pal.py
```

---

## 10. Constantes útiles del prototipo (`main_opa.c`)

```c
#define MAP_WIDTH_TILES   40
#define VIEW_WIDTH_TILES  32
#define MAX_SCROLL_PX     64    // (40-32)*8
#define CAMERA_ANCHOR     120   // píxel X del jugador que fija la cámara
```

Límites jugador actuales: X `0..304`, Y `32..160` (evita HUD superior).

---

## 11. Contacto con sesión anterior

Transcript de la conversación de desarrollo (paletas, scroll, revisión):  
`agent-transcripts/24729b1b-3192-4661-a02a-436bd6d3d3a4/24729b1b-3192-4661-a02a-436bd6d3a4.jsonl`

---

*Documento generado para continuidad del port. Actualizar al cerrar cada hito mayor (paletas, multi-pantalla, colisiones).*
