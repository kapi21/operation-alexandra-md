# ROADMAP - Operation Alexandra (Mega Drive)

Revisado el 2026-11-22. El detalle técnico está en [HANDOFF.md](HANDOFF.md).

## Hecho y confirmado en consola
Pantalla de carga e intro del original · título con BEST/LAST SCORE y "MD VERSION KAPITOSTES 2026" · 50 pantallas con su navegación · héroe, salto, disparo corto/largo en 3 direcciones · todos los enemigos (babosa, ranas, almejas, disparador, planta, torretas, pulpos, bombona) · objetos, puertas y sus cadenas (gasolina, válvula, bombona) · textos del protagonista · luz, nieve y rayo · tiles mortales · jefe y pantalla final · muerte y GAME OVER · pausa como el original · puntuación máxima en SRAM · música y efectos en FM · ritmo de 50 Hz en PAL y NTSC · cambio de pantalla rápido.

## 1. Lo siguiente (pedido por el usuario)
- **Textos en una tabla por idioma** (paso previo): TEXTO_1..7, título, pausa, final, intro y "MD VERSION...". Hoy están escritos en `main.c`, y los de la intro van dentro de la película (son tiles, no texto).
- **Menú de opciones** en el título: idioma (inglés, francés, español), modo desarrollador y volumen de la música.
- **Modo desarrollador**: que el invulnerable (C), el número de pantalla (START + C) y el salto de pantallas (START + dirección) solo funcionen con él activado. Hoy cualquier jugador puede usarlos.
- **Créditos finales** tras la pantalla final (autores del original + versión MD).

## 2. Decidido (22-nov)
- La intro se queda en inglés (el texto está grabado como imagen).
- Sin música propia para el jefe ni el final (el original no la tiene).
- Salidas por los bordes de todas las pantallas: revisadas por el usuario, correctas.

## 3. Ajustes pendientes
- Afinar de oído los timbres FM (`fmPatches` en `sound.c`) y el volumen de la música frente a los efectos.
- Limpieza que queda: ordenar los modos `TEST_*` (varios los cubrirá el modo desarrollador); se podría seguir partiendo `main.c` (enemigos, HUD/textos).

## 4. Mejoras MD opcionales
- Parallax, shadow/highlight, afinar el suavizado de sprites.
