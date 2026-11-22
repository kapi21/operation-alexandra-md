# Ideas — Escena retro / ports de Operation Alexandra

**Fecha:** 10 nov 2026 · **Actualizado:** 17 nov 2026  
**Prioridad histórica:** **C** — minimizar reescritura; reutilizar al máximo el ASM Z80 y los assets CPC.  
**Valoración consola (17 nov 2026):** destino preferido para remake fiel = **Mega Drive** (excl. GX4000).

---

## Problema del enfoque SMS actual

- Prototipo útil: pantalla 18 + héroe + scroll (`bin/test.sms`).
- El camino “analizar ASM → reimplementar todo en C + DevKitSMS” no reutiliza *La Hormigonera*.
- Además el hardware SMS pelea con el diseño: pantallas CPC ≈ **320 px** de ancho lógico (40× tiles 4×8 Mode 0); SMS = **256 px** → scroll artificial. RAM 8 KB vs juego en 64 KB.
- Decisión: **pausar el rewrite completo en C para SMS**. Conservar tools y prototipo como referencia / demo técnica.

---

## Corrección de supuestos (17 nov 2026)

| Antes (docs) | Real |
|--------------|------|
| “~300.000 líneas ASM” | ~**23.000** líneas en `.asm` (incluye pantallas/datos/Arkos); lógica jugable ~**6–7k** |
| “CPC Plus + sprites ASIC” | **CPC clásico 64 KB**, Mode 0, **sprites software** (captura/pinta/restaura + IRQs) |
| SMS como camino natural | Viable como demo; **malo** para remake completo |

Licencia: **GPL v3** (fuente incluido). Remake/port del código OK si el derivado sigue GPL.

---

## Ranking de destinos (sin GX4000)

| Destino | Encaje | Notas |
|---------|--------|-------|
| **1. Mega Drive** | Mejor consola | 320 px nativos; sprites HW; SGDK; rewrite C acotado |
| **2. MSX2** | Mejor reuso ASM | Mismo Z80 + AY; Arkos ya CPC/MSX; hay que rehacer VDP |
| 3. PC Engine | Media-alta | 320 posible; otra CPU; menos tooling que SGDK |
| 4. Master System | Alta (evitar juego completo) | Demo OK; ancho/RAM en contra |
| GG / SG-1000 / etc. | Muy alta | Peor que SMS |

Remake fiel primero; “mejorarlo” (más frames, capas, FM rico) = paso 2.

---

## Enfoques guardados

### A) Mega Drive — remake fiel en SGDK *(recomendado para consola)*

- Reescribir lógica en C (68000) usando el ASM como especificación.
- Reusar pipeline de assets (`tools/`) adaptado a tiles/paletas MD.
- Pros: pantalla 1:1 sin scroll forzado; sprites HW eliminan el motor software del CPC; cartucho grande.
- Contras: cero reuso de código Z80; música AY→YM/PSG a mano.
- Primer hito: pantalla 18 fija + prota + colisiones (sin enemigos).

### B) MSX2 — motor ASM + capa de vídeo nueva *(recomendado bajo prioridad C / reuso)*

- Reutilizar lógica Z80 (prota, enemigos, colisiones, pantallas/supertiles).
- Reescribir solo entrada / VDP / sonido (AY ya compatible en espíritu; Arkos CPC/MSX existe).
- Pros: misma CPU; no tirar el ASM; escena MSX fuerte en España.
- Contras: no es “consola de salón”; adaptar pintado y posible ajuste de ancho.
- Esfuerzo: medio-alto, menor que “juego nuevo” si se desacopla bien el render.

### C) SMS con capa fina (no rewrite en C)

- Conservar módulos ASM del motor; sustituir solo el pintado.
- Pros: aprovecha trabajo SMS; otra consola real.
- Contras: 256 px / 8 KB; el atasco vuelve si se vuelve a C.
- Uso realista: **demo / escena**, no producto completo.

### D) Seguir en CPC / cartucho Plus — producto nuevo, mismo engine

- Expansión, editor, making-of, más pantallas.
- Pros: reuso ~100% ASM/assets.
- Contras: no es port a otra plataforma.
- Esfuerzo: bajo-medio.

---

## Entregables posibles para la escena (sin juego completo)

- Demo técnica SMS (pantalla 18) empaquetada y documentada.
- Pipeline de conversión CPC Mode 0 → tiles/paletas (tools reutilizables).
- Making-of técnico / docs del motor (ya hay material en `docs/`).
- Vertical slice MD o MSX2 (1–2 pantallas).

---

## Estado de decisión

| Pregunta | Respuesta |
|----------|-----------|
| ¿Port / remake a otra máquina? | Sí |
| ¿Remake fiel primero? | Sí (mejoras = después) |
| ¿SMS juego completo? | No (pausado) |
| ¿Consola preferida? | **Mega Drive** (confirmado) |
| ¿Alternativa max-reuso ASM? | MSX2 (aparcado) |
| ¿Siguiente paso formal? | Scaffold `ports/md/` + fondo pantalla 18 en SGDK |

---

## Relación con el repo

| Ruta | Rol |
|------|-----|
| `operation-alexandra/` | Fuente original CPC (no tocar salvo referencia) |
| `ports/sms/` | Artefactos y notas del experimento SMS |
| `src/`, `tools/`, `bin/` | Prototipo SMS vivo (`build_test.bat`) |
| `docs/handoff.md` | Estado técnico SMS |
| `HANDOFF.md` | Estado de sesión (raíz) |
| Este archivo | Decisiones e ideas de dirección |

*Actualizar cuando arranque `ports/md/` o se confirme MSX2.*
