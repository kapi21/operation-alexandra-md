# Continuar el port — guía rápida para otra sesión

**Proyecto:** `c:\@MIS PROYECTOS\OPA_SMS`  
**Última actualización:** 10 nov 2026  
**Documento principal:** [handoff.md](handoff.md) (detalle técnico SMS)  
**Dirección actual:** [ideas-escena-retro.md](ideas-escena-retro.md) (consola preferida **Mega Drive**; MSX2 = max reuso ASM; SMS rewrite pausado)

---

## 1. Arranque en 30 segundos

```powershell
cd "c:\@MIS PROYECTOS\OPA_SMS"
.\build_test.bat
```

- ROM: `bin\test.sms`
- Controles: cruceta, Alexandra se mueve; scroll horizontal al pasar X=120 (ancla cámara)
- Solo **pantalla 18** + héroe (sin enemigos ni cambio de sala)

---

## 2. Estado actual (qué hay / qué falta)

### Funciona
- Mapa 40×24 tiles, ventana 32×24, scroll **pixel-perfect** (`ScrollX` + nametable circular)
- 79 tiles de fondo consolidados en VRAM @256
- Paleta fondo `PALETA0` → `palette_bg.c`
- Paleta sprites `TINTAS_JUEGO` → `palette_hero` en `assets_alexandra.c`
- 12 animaciones Alexandra (caminar 0–3, reposo frame 1), espejado izquierda en VRAM @106

### Falta (orden sugerido)
1. Validar piel/ojos en emulador (ink 9 = `0x0B` manual; ink 3 = `0x30` azul CPC)
2. `build_map.py` → resto de pantallas (51 niveles)
3. Transiciones entre pantallas (bytes navegación en cada `PANTALLA_xx`)
4. Colisiones (`H Colisiones.asm`)
5. Enemigos, HUD, música

---

## 3. Mapa de VRAM y paletas (memoria viva)

| Recurso | Posición VRAM / slot | Archivo |
|---------|----------------------|---------|
| Sprites Alexandra (der.) | tiles 10–105 | `assets_alexandra.c` |
| Sprites Alexandra (izq., espejo) | tiles 106–201 | generado en runtime `load_mirrored_tiles` |
| Fondo consolidado | tiles 256–334 (79 únicos) | `assets_maps.c` |
| Paleta sprites | `SMS_loadSpritePalette` | `palette_hero[]` |
| Paleta fondo | `SMS_loadBGPalette` | `palette_bg[]` |

### `palette_hero` actual (manual en ink 9)

```c
// src/assets_alexandra.c — TINTAS_JUEGO + ajuste piel
0x00,0x00,0x20,0x30,0x02,0x32,0x08,0x03,0x28,
0x0B,  // ink 9: piel — era 0x0A (estricto CPC); 0x0B = naranja cálido
0x2A,0x3A,0x0B,0x2B,0x0F,0x3F
```

**Hallazgo sprite:** la piel en el `.bin` usa **ink 9** (CPC Amarillo `0x5E`), no ink 13 (Rosa). El ojo es **ink 3** (Azul brillante `0x55`), 1 píxel en frame reposo.

---

## 4. Comandos para regenerar assets

Ejecutar desde la raíz del repo:

| Qué | Comando | Genera |
|-----|---------|--------|
| Mapa + tiles fondo p.18 | `python tools/build_map.py` | `src/map_data.c`, `src/assets_maps.c` |
| Sprites Alexandra | `python tools/generate_alexandra_v2.py` | `src/assets_alexandra.c` (ver rutas abajo) |
| Paleta fondo | `python tools/map_pal.py` | `src/palette_bg.c` |
| Ver paletas en consola | `python tools/gen_sprite_palette.py` | solo stdout (copiar a .c) |
| Compilar | `.\build_test.bat` | `bin\test.sms` |

Tras regenerar `.c`, siempre ejecutar `build_test.bat`.

---

## 5. Trampas conocidas (no repetir errores)

| Problema | Causa | Solución |
|----------|-------|----------|
| Glitches vigas/suelo | Tileset 1 en sección 3 del mapa CPC | `build_map.py`: `ts = 0` siempre en sección 3 |
| Fondo con colores del héroe | Cargar `palette_hero` como BG | Usar `palette_bg` + `SMS_loadBGPalette` |
| Tirones / arrastre mapa | Redibujar todo el nametable | Nametable circular + una columna en VBlank |
| Linker `divunsigned` | `% 32` en `unsigned char` | Usar `& 31` en `main_opa.c` |
| Índices fondo > 511 | Dos tilesets completos en VRAM | Consolidar tiles únicos en `build_map.py` |
| `generate_alexandra_v2` falla | `base_dir` hardcodeado a `d:\...` | Corregido: usa ruta del script (ver `tools/`) |
| Piel verde-oliva en SMS | CPC Amarillo → SMS `0x0A` frío en LCD | Ajuste actual ink 9 = `0x0B`; política por decidir |

---

## 6. Fuentes CPC imprescindibles

```
operation-alexandra/project/
  H Bloques1KB.asm      → TINTAS_JUEGO (sprites)
  H Data.asm            → PALETA0..7, TINTAS_JUEGO3/4, penumbra
  H Binarios.asm        → INCBIN tilesets y sprites
  H Pantallas-Tiles.asm → lógica tileset sección 3
  H Colisiones.asm      → (pendiente port)
  vs 1/pantallas/pantalla18.asm
  vs 1/tileset0.bin, tileset1.bin
  Alexandre/hero-sup-izq.bin, hero-inf-der.bin
```

---

## 7. Constantes del prototipo (`main_opa.c`)

```c
MAP_WIDTH_TILES   = 40
VIEW_WIDTH_TILES  = 32
MAX_SCROLL_PX     = 64      // (40-32)*8
CAMERA_ANCHOR     = 120
player_x          0..304
player_y          32..160    // evita HUD
```

Scroll: `SMS_setBGScrollX((unsigned char)(256 - scroll_px))`.

---

## 8. Previews de diagnóstico (generados)

| Archivo | Uso |
|---------|-----|
| `docs/alexandra_cpc_preview.png` | Sprite con paleta CPC real |
| `docs/compare_cpc_sms.png` | CPC vs SMS |
| `docs/compare_3way.png` | CPC / SMS antes / piel `0x0B` |

Regenerar comparativas: ejecutar scripts Python sueltos de la sesión (no hay script único aún; opcional crear `tools/preview_hero.py`).

---

## 9. Índice de documentación

| Doc | Contenido |
|-----|-----------|
| [handoff.md](handoff.md) | Handoff técnico completo |
| [continuar.md](continuar.md) | Este archivo — inicio rápido |
| [task.md](task.md) | Checklist de tareas |
| [implementation_plan.md](implementation_plan.md) | Plan consolidación VRAM 9 bits |
| [CONVERSION_NOTES.md](CONVERSION_NOTES.md) | CPC↔SMS colores y sprites |
| [CPC_FORMAT.md](CPC_FORMAT.md) | Formatos gráficos CPC |
| [arquitectura_cpc.md](arquitectura_cpc.md) | Motor original |

---

## 10. Transcript de la sesión de desarrollo

Historial de decisiones (scroll, paletas, bugs):  
`C:\Users\jaime\.cursor\projects\c-MIS-PROYECTOS-OPA-SMS\agent-transcripts\24729b1b-3192-4661-a02a-436bd6d3d3a4\24729b1b-3192-4661-a02a-436bd6d3a4.jsonl`

Buscar en el JSONL: `palette_hero`, `scroll`, `build_map`, `TINTAS_JUEGO`, `nametable`.

---

## 11. Próxima acción recomendada

1. Leer [ideas-escena-retro.md](ideas-escena-retro.md) / [HANDOFF.md](../HANDOFF.md) y confirmar vertical slice **MD**, MSX2, o solo demo SMS.
2. Si solo se quiere enseñar el SMS: empaquetar `bin\test.sms` como demo técnica (no ampliar el rewrite en C).
3. Organización del repo: ver `archive/`, `ports/sms/`, `docs/notes/`.
