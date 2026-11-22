# ROADMAP - Operation Alexandra (Mega Drive)

Revisado el 2026-11-22. El detalle técnico está en [HANDOFF.md](HANDOFF.md).

## Hecho y confirmado en consola
Pantalla de carga e intro del original · título con BEST/LAST SCORE y "MD VERSION KAPITOSTES 2026" · 50 pantallas con su navegación · héroe, salto, disparo corto/largo en 3 direcciones · todos los enemigos (babosa, ranas, almejas, disparador, planta, torretas, pulpos, bombona) · objetos, puertas y sus cadenas (gasolina, válvula, bombona) · textos del protagonista · luz, nieve y rayo · tiles mortales · jefe y pantalla final · muerte y GAME OVER · pausa como el original · puntuación máxima en SRAM · música y efectos en FM · ritmo de 50 Hz en PAL y NTSC · cambio de pantalla rápido.

## 1. Lo siguiente (pedido por el usuario)
- **Textos en una tabla por idioma** (paso previo): TEXTO_1..7, título, pausa, final, intro y "MD VERSION...". Hoy están escritos en `main.c`, y los de la intro van dentro de la película (son tiles, no texto).
- **Menú de opciones** en el título: idioma (inglés, francés, español), modo desarrollador y volumen de la música.
- **Modo desarrollador**: que el invulnerable (C), el número de pantalla (START + C) y el salto de pantallas (START + dirección) solo funcionen con él activado. Hoy cualquier jugador puede usarlos.
- **Créditos finales** tras la pantalla final (autores del original + versión MD).

## 2. Por decidir
- **Intro en otros idiomas**: el texto está grabado como imagen. Para traducirla habría que volver a escribirlo encima con la fuente de la intro (que ya tenemos en tiles) en vez de reproducir la película tal cual.
- **Intro, avanzar página con un botón**: en el original una tecla en el triángulo ► pasa a la página siguiente; aquí un botón salta toda la intro (la música va grabada junto con la imagen).
- **Música propia del jefe y del final**: el original no la tiene (solo menú, juego e intro); sería un añadido de la versión MD.
- **Efecto `FX_imp_disp_prota`** (impacto de una bala enemiga contra la del héroe): está en la lista del original pero no lo usamos.

## 3. Ajustes y comprobaciones pendientes
- Afinar de oído los timbres FM (`fmPatches` en `main.c`) y el volumen de la música frente a los efectos.
- Animación de la planta: la tabla tiene 26 valores para 30 pasos (los 4 últimos muestran el fotograma 0); comprobar con `DSPR_PLANTA_ABRE`.
- Pulpo: comprobar si en el original gira al tocar al héroe y si se voltea según la dirección.
- Repasar en una partida completa: salidas por todos los bordes de cada pantalla y entradas que caigan dentro de un muro.

## 4. Limpieza del código (no cambia nada en pantalla)
- Quitar restos de versiones anteriores: `SYS_disableInts` en `hudPut`/`restoreStatic`/`titleText`/`openDoor` (la HInt ya solo lleva el sonido), `hintN`, `sfxUpdate()` vacío, comentarios desfasados.
- Comprobar que `SPR_addSprite` no devuelve NULL antes de usar el sprite.
- Partir `main.c` (unas 1.750 líneas) en sonido, enemigos, HUD/textos, pantallas e intro.
- Ordenar los modos `TEST_*`: varios los cubriría el modo desarrollador.
- Herramientas: `build_map.py` aún tiene una función `main()` del experimento SMS (escribe en `src/`); `export_md_collision.py` está obsoleto.

## 5. Mejoras MD opcionales
- Parallax, shadow/highlight, afinar el suavizado de sprites.
