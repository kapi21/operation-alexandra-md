# ROADMAP - Operation Alexandra (Mega Drive)

Revisado el 2026-11-22. El detalle técnico está en [HANDOFF.md](HANDOFF.md).

## Hecho y confirmado en consola
Pantalla de carga e intro del original · título con BEST/LAST SCORE y "MD VERSION KAPITOSTES 2026" · 50 pantallas con su navegación · héroe, salto, disparo corto/largo en 3 direcciones · todos los enemigos (babosa, ranas, almejas, disparador, planta, torretas, pulpos, bombona) · objetos, puertas y sus cadenas (gasolina, válvula, bombona) · textos del protagonista · luz, nieve y rayo · tiles mortales · jefe y pantalla final · muerte y GAME OVER · pausa como el original · puntuación máxima en SRAM · música y efectos en FM · ritmo de 50 Hz en PAL y NTSC · cambio de pantalla rápido.

## 1. Hecho el 22-nov (falta probar en consola)
- Textos en inglés, español y francés; menú del título (START GAME / OPTIONS / CREDITS); opciones (idioma, volúmenes, dificultad, botones, arriba = salto, prueba de sonido, ver intro, borrar récord) guardadas en SRAM; créditos (al final del juego: presentación de personajes y rodillo con el héroe corriendo); modo desarrollador con ↑↑↓↓←→←→BA; la intro se repite tras 30 s en el título.

## Sonido (pedido el 22-nov)
- **Disparo del héroe**: sustituir `FX_disparo_prota` (y el largo) por un sonido que suene más a disparo de arma (golpe seco de ruido con ataque fuerte y cola corta, quizá con un "chasquido" FM grave), como se hizo con las explosiones (`synth_*` en `export_md_sound.py`).
- **Puerta automática**: sustituir `FX_abre_puerta` por un sonido de puerta mecánica/neumática (zumbido de motor que sube + golpe al final), sincronizado con la apertura tile a tile de `openDoor`.
- Probar varias versiones con la prueba de sonido y elegir de oído en la consola.

## Ideas para después (propuestas el 22-nov, por orden de interés)
- **Mapa en la pausa**: las 50 pantallas, las visitadas iluminadas y dónde estás (se puede generar con la navegación y `mapa operation alexandra.jpg`).
- **Estadísticas al final**: tiempo de partida, enemigos eliminados y objetos encontrados; "mejor tiempo" en la SRAM.
- **Continuar** al morir desde la última pantalla manteniendo los objetos (quizá solo en fácil; el original es una vida).
- **Versión release**: cabecera y checksum de la ROM, prueba en consola NTSC y varios emuladores, README de descarga con el código (GPL).
- **Cartucho físico**: ROM de 768 KB + SRAM en placa reproducible, con carátula y manual a partir del original.
- Revisar las traducciones al francés con alguien nativo.
- Afinar de oído los timbres FM con la prueba de sonido.

## 2. Decidido (22-nov)
- La intro se queda en inglés (el texto está grabado como imagen).
- Sin música propia para el jefe ni el final (el original no la tiene).
- Salidas por los bordes de todas las pantallas: revisadas por el usuario, correctas.

## 3. Ajustes pendientes
- Limpieza que queda: ordenar los modos `TEST_*` (varios los cubrirá el modo desarrollador); se podría seguir partiendo `main.c` (enemigos, HUD/textos).

## 4. Mejoras MD opcionales
- Hecho (22-nov, opción MODO MD): fundidos, penumbra con el modo sombra y copos de nieve en dos capas.
- Pendiente: afinar el suavizado de sprites; parallax de verdad (necesitaría gráficos nuevos en capas).
