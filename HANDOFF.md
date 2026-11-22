# HANDOFF - Operation Alexandra (Mega Drive)

_Actualizado: 2026-11-22. Qué falta y en qué orden: [ROADMAP.md](ROADMAP.md)._

## Estado
Remake de *Operation Alexandra* (Amstrad CPC 64 KB, 2018, GPL v3) para **Mega Drive** con SGDK 2.11: esencia del original y tecnología MD.
El juego está completo y jugable de principio a fin, y el usuario lo ha probado en consola real (Mega Drive con Mega EverDrive Pro por USB):
pantalla de carga e intro del original, título con BEST/LAST SCORE, 50 pantallas, todos los enemigos, objetos y puertas, efectos de luz, nieve y
rayo, jefe, pantalla final, pausa como el original, puntuación máxima en SRAM y música/efectos en FM.

- Repositorio: git en la raíz, rama `main`, remoto **privado** https://github.com/kapi21/operation-alexandra-md. Commit + `git push` cada vez que el usuario confirma una ROM en consola.
- El experimento de port a Master System se quitó del repositorio (sigue en el historial, commit `cb3c1be`).

## Compilar y probar
- **Compilar siempre desde PowerShell**: `& .\ports\md\build.bat` (desde bash falla sin avisar por el espacio de la ruta). ROM: `ports/md/out/rom.bin`.
- **Consola**: `ports\md\deploy.bat` compila y envía a la EverDrive (`megalink`, la consola encendida en el menú de la EverDrive y el USB conectado; si no, `boot timeout`).
- **Emulador**: `blastem\blastem.exe ports\md\out\rom.bin`. BlastEm no recibe teclas con otra ventana al frente: por eso los modos de prueba guiados. Capturar solo la ventana de BlastEm (nunca el escritorio).
- **Modos de prueba** (`build.bat "EXTRA_FLAGS=-D..."`; borrar antes `out/src/main.o` y `out/src/*.d`): `TEST_INPUT` (secuencia guiada + x/y/hp/pantalla en la fila 27; con `TEST_AIM`, `TEST_WARPSEQ`, `TEST_WALKR`, `TEST_PAUSE`, `TEST_FEET`), `TEST_SCREEN=n TEST_X TEST_Y` (empieza en esa pantalla), `TEST_JUMPSTART`, `TEST_LONGSHOT`, `TEST_DIE`, `TEST_DBG`, `TEST_BOSS` (+ `TEST_BOSSEND`, `TEST_BOSSHIT`, `TEST_NOWAIT`), `TEST_BOMB`, `TEST_TITLE`, `TEST_TITLEAUTO`, `TEST_INTRO`, `TEST_LOADTIME` (mide `loadScreen`). Los builds de prueba se saltan la intro y el título.
- Tras borrar o renombrar `.c`/`.h`, limpiar `out/src/*.d` o make falla con "No rule to make target".

## Controles
A dispara; B (o arriba sin disparar) salta; abajo se agacha; en el suelo disparando: arriba = vertical, arriba + izq/der = diagonal (disparando en el suelo no anda, como el original).
START = pausa (CONTINUE/EXIT). Depuración, de momento siempre disponible: **C** = invulnerable (G en el HUD), **START + C** = número de pantalla en el HUD, y con él visible **START + dirección** = saltar de pantalla (izq/der ±1, arriba/abajo ±10).

## Cómo está hecho (`ports/md/`)
- `src/main.c`: el juego (unas 1.600 líneas); `src/sound.c/.h`: reproductor FM/PSG y la HInt del sonido (`soundInit`, `fxPlay`, `songPlay`, `soundStop`, `soundClick`); `src/intro.c/.h`: pantalla de carga e intro; `src/game.h`: lo de `main.c` que usan los otros módulos (`frameEnd`, `titleText`, `titleBase`). Generados (no editar a mano): `world_data.c` (pantallas), `hud_data.c`, `title_data.c`, `light_data.c`, `sound_data.c`, `intro_data.c`. Sprites en `res/*.png` + `res/resources.res`.
- **Ritmo**: la lógica va a **50 pasos/s** como el CPC en cualquier consola: `frameEnd()` espera un vblank de más cada 5 pasos en NTSC. Un "paso" del original son 2 fotogramas de 50 Hz. Todos los temporizadores usan los valores del ASM.
- **Paletas**: PAL0/PAL1 = fondo de la pantalla (2 por pantalla, por tile); PAL2 = sprites del juego y retrato del HUD (fija, `tools/sprite_palette.txt`); PAL3 = HUD. En las pantallas de luz (18-21, 27-29) el fondo usa solo PAL0 y los sprites del juego van en PAL1 (`sprPal`), para oscurecer todo junto sin tocar el retrato.
- **Paletas solo en el vblank**: cambiar la CRAM con el haz dibujando deja puntos de basura en consola (no en emuladores). `applyPal`/`bossFlashPal` solo marcan `palPending` y `frameEnd` escribe justo después de `SYS_doVBlankProcess`.
- **VRAM**: HUD desde `TILE_USER_INDEX`, fondo detrás (`BG_TILE_BASE`), fuente del título en `BG_TILE_BASE + 160`; sprites al final (SGDK). La pantalla de carga y la intro usan la zona de usuario antes de cargar nada más.
- **Pantallas**: `loadScreen` sube los tiles por DMA desde la ROM y el mapa con una sola `VDP_setTileMapDataRectEx` (~0,8 fotogramas). Navegación del original: 2 bytes por pantalla; entradas: der → x=0, izq → x=296, abajo → y=48, arriba → y=184. Zona de juego y 48..208.
- **Interrupciones**: la HInt (cada 48 líneas, justo bajo el HUD) solo lleva el sonido con un acumulador para dar 50 Hz exactos (`sHintRate` 240 NTSC / 200 PAL). El YM2612 solo se toca desde `soundTick` y **pidiendo el bus del Z80** (`Z80_getAndRequestBus`), o en consola no suena.
- **DMA**: `VDP_loadTileData(..., DMA)` desde un array local falla (la DMA corre después); usar CPU o datos `const` en ROM.

## Generadores (`tools/`, Python 3.11 + numpy + Pillow + `z80`; ejecutar desde la raíz, sin argumentos)
- `export_md_world.py` → `world_data.c/.h`: pantallas 0..50 (fondo sin suavizar, 2 paletas por kmeans, colisión ≥137 sólido / 132..136 mortal, navegación, enemigos, objetos, nieve, luz, rayo). Usa `stiles-new1.asm`, `build_map.py`, `build_map_md.py`, `export_md_bg.py` (solo `kmeans`, `md_word`, `SIGMA`, `NPAL`).
- `build_sprites_md.py` (con `build_hero_md.py` y `build_enemies_md.py`) → `res/*.png` con la paleta compartida. `export_md_hud.py` → HUD (+ fuentes morada/rojo1/rojo2 y `docs/preview_hud.png`). `export_md_title.py` → fuentes del título. `export_md_light.py` → tabla de penumbra.
- `export_md_sound.py` → `sound_data.c`: `arkos.py` (port a Python del reproductor Arkos Tracker 1 del original) ejecuta las canciones y los efectos a 50 Hz y convierte los registros del AY a FM (música: canales FM 1-3, 10 bytes/fotograma; efectos: FM 4-5, 4 bytes/fotograma; ruido en el PSG). Explosiones sintetizadas (`BOOMS`). Timbres en `fmPatches` de `main.c`.
- `export_md_intro.py` → `intro_data.c`: lee el disco con `dsk_extract.py`, ejecuta la intro en un Z80 emulado (`cpc_intro_emu.py`, pinta con `cpc_render.py`) y la guarda como película. `z80dis.py` = desensamblador para investigar binarios. `extract_pdf.py` sacó el texto del manual y el making-of.

## Reglas del original ya implementadas (el ASM de `operation-alexandra/project/` es la verdad)
- **Héroe**: hitbox x+4..x+19 de 24x24; anda 2 px/fotograma; salto `PATH_SALTO_VERTICAL` 8,8,6,6,4,4,2,2 + 3 pasos de pausa (al chocar con el techo no se corta, sigue la pausa); caída 2,4,4,6,6,8 y luego 8. Vida 10 segmentos, respingo de 3 pasos hacia atrás (`PATH_RESPINGO`), 60 pasos invulnerable. Al recibir una herida suena `FX_imp_enem_prota`; si es una bala enemiga suena además `FX_imp_disp_prota` y el héroe se gira hacia quien dispara (el respingo le empuja en la dirección de la bala). Empieza en la pantalla 18 en x=16, y=136.
- **Disparo**: 5 balas, cadencia 24 fotogramas (`INTERVALO_DISPARO` 12 pasos). Corto por defecto (18 fotogramas horizontal, 14 diagonal, 17 vertical); la Tommy Gun (objeto 10, pantalla 10) da el largo.
- **Enemigos** (`EnemyDef` = y, x, range, dir, type, cad; tipos 0 babosa, 1 rana corredora, 2-5 almejas fácil/difícil horizontal/vertical, 6 disparador, 7 rana saltadora, 8 planta, 9 torreta, 10 torreta de 1 impacto, 11-12 pulpo sin/con disparo, 13 bombona; máximo 6 por pantalla y 3 balas enemigas): velocidad literal 4 px cada (cad+1) pasos (la babosa algo más lenta a petición, a saltos de 4 px); vulnerabilidad de `colision_Disparos`; destello blanco 4 fotogramas; explosiones grande (16x16) o pequeña (16x8) de 7 pasos. Balas enemigas en línea recta hacia el héroe a 2 px/fotograma; la planta lanza 2 bolas en parábola (`PATH_PARABOLA`). Pulpo: cabeza 16x16 que choca y recibe balas; cambia de sentido si su siguiente paso choca con el héroe (`colision_SPRITE0`); al morir los pies se quedan y son un objeto sólido al que se puede subir. Planta: animación `DSPR_PLANTA_ABRE` de 30 pasos (5 + 20 + 5).
- **Objetos y puertas** (`STA_OBJETO` de `H Binarios.asm`, `StaticDef.kind`: 0 botiquín, 1 arma, 2 objeto que se lleva, 3 generador, 4 botonera, 5 puerta, 6 texto, 7 válvula rota, 8 botonera de la 7, 9 decorado, 10 texto del jefe): zona de recogida = objeto + 1 tile por lado. Cadena de la gasolina (lata 20 → generador 28 → botonera 21 → puerta 6), de la válvula (válvula 4 → válvula rota 25 → botonera 15 → puerta 13) y de la bombona (pantalla 7: destruirla abre la puerta 8). Textos TEXTO_1..7 letra a letra en el HUD con chasquido.
- **Luz**: sin el generador, las pantallas 18-21 parpadean (250..760 pasos normal, luego 50 con oscuridad al azar 176/256) y 27-29 en penumbra; al usar la lata, 50 pasos de parpadeo y luz normal.
- **Nieve** (1,4,5,26 y 2,3,6,17): los tiles de cielo van con el índice de tinta como color en PAL1 y `snowPal[8]` rota cada 2 fotogramas (`PALETA0..7` de `H Data.asm`).
- **Rayo** (pantallas 33+ con tinta 8: 33-43 y 45-49): la tinta 8 va al índice 15 de PAL0/PAL1 y alterna naranja #4E / amarillo #4A cada 2 fotogramas (`myInt2..4`).
- **Tiles mortales** `DUREZAS_MATAN` 132..136: sólidos y hieren al pisarlos, empujarlos o darse con la cabeza.
- **Jefe** (pantalla 41, `H Boss.asm`): al cruzar la zona de texto, TEXTO_5 + TEXTO_6 y aparecen las 4 torretas (40 fotogramas entre cada una); 30 vidas; caja de impacto ajustada en consola al centro amarillo del ojo (centro de la bala en x 152..168, y 105..120); destello de paleta clara. Al morir: explosiones con temblor (250 pasos), TEXTO_7, 250 más, +50 puntos + vida, pantalla 50 sin HUD con los textos finales y vuelta al título.
- **Muerte**: explosión grande, 150 pasos de temblor del fondo, GAME OVER y título a los 400.
- **Título** (pantalla 0, `Pinta_texto_Menu`): BEST/LAST SCORE, PRESS FIRE parpadea cada 25 y, tras pulsar, ~3 s rápido; "MD VERSION KAPITOSTES 2026". Bucle título → partida → título (`resetGame`).
- **Pausa** (`Pinta_HUD_Input_Fin`): todo el HUD es un panel, PAUSE en morado, la opción elegida en rojo2 con triángulo y la otra en rojo1; START dentro = CONTINUE.
- **SRAM**: 12 bytes (marca `OPA1`, puntuación y su complemento); se guarda al acabar la partida y al pausar. En la EverDrive, volver al menú con reset antes de apagar.
- **Pantalla de carga e intro** (no están en el código fuente, sino en el disco: `LOADERSP.SCR`, `DISC.BIN` = cargador + intro desde #118B, `RUSO.EXO` = juego comprimido, `INIRUSO.BIN`): carga con la paleta del cargador (#0BD0), ~5 s o un botón, y "MD VERSION KAPITOSTES 2026" en el borde inferior. La intro (~70 s, hasta DECRUNCHING) se emula en Python y se guarda como película: cambios de celdas 8x8 que duran ≥3 fotogramas (570 tiles, 4.813 cambios), 97 paletas y la música + chasquidos sacados de los registros del AY (parches '0,3,4'). En la MD: plano B con prioridad y vscroll −4; debajo, en el plano A, un tile liso con la tinta 0 (PAL1[2]); el fondo/overscan = color del borde (PAL1[1]). Como en el original (#16B8 escribe, #166F espera con ►): A/B/C mientras se escribe completa el texto y en la espera pasa de página (`in_pages`: inicio de escritura, espera y fundido de cada una de las 8 páginas, sacados con puntos de control del emulador); START sale de la intro. La música (canales B y C del AY) suena seguida y los chasquidos del diálogo (canal A) van aparte en `in_click`, ligados al fotograma de la película (`soundClick`). Solo al encender.

## Trucos y problemas conocidos
- **CPC Mode 0**: orden de bits estándar (`byte = p0b0 p1b0 p0b2 p1b2 p0b1 p1b1 p0b3 p1b3`). Las 8 filas de cada tile de tileset0/1 están en orden de escritura (1,2,4,3,7,5,6,8; `decode_cpc_tile` las recoloca). Los sprites de 16 filas vienen con las filas alternas.
- **Tinta #4F = magenta pastel (255,128,255)**: `CPC_HW[0x4f]` de `gen_sprite_palette.py` está mal (verde). `cpc_render.HW` lo corrige. La tinta 0 de los tiles del juego es #4F (puntos rosas de los cristales de hielo).
- Paleta de juego = `TINTAS_JUEGO` (no `PALETA0-7`, que son la nieve/HUD). Texto del original = glifo (pen 0) relleno con el degradado de un tile LUT (34 verde, 35 morado, 36 rojo1, 37 rojo2).
- Fondos sin suavizar (`SIGMA=0`: con suavizado se borraban letras y esvásticas); sprites suavizados con `mdgfx.py`.
- Windows: rutas con espacios y `@`: en `.bat` usar `"%~dp0"`; escribir ficheros con la herramienta Write, no con `printf` de bash.
- Comparar los gráficos con capturas del original que da el usuario, no solo con un render propio (que puede compartir el mismo error).

## Archivos clave
- `operation-alexandra/project/*.asm` y `vs 1/` — fuente original (`H Prota vs 2.asm`, `H Disparo.asm`, `H Colisiones.asm`, `H Malos.asm`, `H Boss.asm`, `H Binarios.asm` = pantallas/enemigos/navegación/objetos, `H Data.asm` = textos, sonidos y paletas, `H Interrupciones.asm` = rasters, nieve y rayo, `H Pantallas-Tiles.asm` = HUD). `operation-alexandra/operation-alexandra.dsk` = disco (pantalla de carga e intro).
- `operation-alexandra/documents/` — manual y making-of (texto en `docs/`).
- `ports/md/`, `tools/`, `everdrive/` (scripts de megalink; el `.exe` se instala aparte), `blastem/` (local, fuera del repo).
