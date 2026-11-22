# Tareas — Operation Alexandra SMS

> Checklist del experimento SMS. Detalle en [handoff.md](handoff.md) y arranque en [continuar.md](continuar.md).  
> **Dirección nov 2026:** [ideas-escena-retro.md](ideas-escena-retro.md) — no ampliar Fases 2–3 en C hasta confirmar enfoque.

## Fase 1 — Pantalla 18 (prototipo)

- [x] `build_map.py`: decodificar tilesets, aspecto 4×8→8×8, consolidar tiles únicos
- [x] Generar `map_data.c`, `assets_maps.c` (79 tiles, índices 256+)
- [x] `main_opa.c`: cargar fondo consolidado, paleta BG separada
- [x] Corregir tileset sección 3 (`ts = 0`, motor CPC)
- [x] `palette_bg` desde `PALETA0` (`map_pal.py`)
- [x] Scroll suave: nametable circular + `SMS_setBGScrollX`
- [x] Evitar linker `divunsigned` (`& 31` en lugar de `% 32`)
- [x] `palette_hero` desde `TINTAS_JUEGO` (`gen_sprite_palette.py`)
- [x] Ajuste visual piel: ink 9 → `0x0B` (naranja cálido)
- [x] Quitar enemigos de prueba de la ROM
- [ ] Validar en emulador: fondo, scroll, colores piel/ojo del héroe

## Fase 2 — Contenido

- [ ] `build_map.py`: parametrizar pantalla (CLI) y/o batch 51 pantallas
- [ ] Paleta de fondo por pantalla (`PALETA1`…`7`, efectos)
- [ ] Transiciones entre pantallas (navegación ASM)
- [ ] Colisiones con mapa

## Fase 3 — Juego

- [ ] Enemigos + paletas (`TINTAS_JUEGO3/4`, etc.)
- [ ] HUD, objetos, puertas
- [ ] Música (Arkos / bins en `musica/`)
