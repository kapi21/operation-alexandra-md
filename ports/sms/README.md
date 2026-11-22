# Port SMS — estado

**Estado:** prototipo pausado (rewrite en C atascado).  
**Dirección (2026-11-17):** remake en **Mega Drive** preferido; SMS = demo/referencia. Ver `docs/ideas-escena-retro.md` y `HANDOFF.md`.

## Qué funciona

- ROM: `bin/test.sms` (raíz del repo)
- Build: `.\build_test.bat` (desde la raíz)
- Contenido: pantalla 18 + Alexandra + scroll suave

## Layout en el repo

| Ruta (desde raíz) | Contenido |
|-------------------|-----------|
| `src/` | Fuentes del prototipo vivo |
| `tools/` | Conversores CPC→SMS |
| `bin/`, `build/` | ROM e IHX |
| `ports/sms/artifacts/` | assets/output/sprites de experimentos |
| `archive/sms-experiments/` | código y pruebas antiguas |

## Docs

- `docs/handoff.md`, `docs/continuar.md`
- Decisión de dirección: `docs/ideas-escena-retro.md`
