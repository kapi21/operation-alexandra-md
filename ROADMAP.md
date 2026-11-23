# ROADMAP - Operation Alexandra (Mega Drive)

Revisado el 2026-11-22. El detalle técnico está en [HANDOFF.md](HANDOFF.md).

## Hecho y confirmado en consola
Pantalla de carga e intro del original · título con BEST/LAST SCORE y "MD VERSION KAPITOSTES 2026" · 50 pantallas con su navegación · héroe, salto, disparo corto/largo en 3 direcciones · todos los enemigos (babosa, ranas, almejas, disparador, planta, torretas, pulpos, bombona) · objetos, puertas y sus cadenas (gasolina, válvula, bombona) · textos del protagonista · luz, nieve y rayo · tiles mortales · jefe y pantalla final · muerte y GAME OVER · pausa como el original · puntuación máxima en SRAM · música y efectos en FM · ritmo de 50 Hz en PAL y NTSC · cambio de pantalla rápido · textos en inglés, español y francés · menú del título, opciones guardadas en SRAM y créditos · presentación de personajes y rodillo final · modo desarrollador · MODO MD (fundidos, penumbra con sombra del VDP, nieve de copos en tres capas) · sonidos nuevos de disparo y puerta · enemigos `_IZQ` arrancando como el original.

## Ideas para después (propuestas el 22-nov, por orden de interés)
- **Mapa en la pausa**: hecho el 23-nov (C en la pausa; solo las pantallas visitadas; marco amarillo en la actual). Confirmado en consola. Luego, quizá: iconos de los objetos clave (lata, válvula, Tommy Gun).
- **Estadísticas al final**: hecho el 23-nov (informe de la misión al ganar y al morir; mejor tiempo en la SRAM). Confirmado en consola.
- **Continuar** al morir desde la última pantalla manteniendo los objetos (quizá solo en fácil; el original es una vida).
- **Versión release**: hechas v0.9 y v1.0 (cabecera, checksum, versión en el título, `release/README.txt`). Probado el 23-nov: consola PAL y NTSC perfecto; PicoDrive (RetroArch 1.22.2) bien; MD.emu 1.5.58 bien, pero la música suena muy aguda (en consola y PicoDrive no; seguramente el emulador no imita el filtro de paso bajo de la consola). Genesis Plus GX y Kega Fusion perfectos. **v1.0 sacada el 23-nov** (`release/operation-alexandra-md-v1.0.bin`).
- **Versión MSU-MD** (preguntado el 22-nov): música en calidad CD con el Mega CD o una Mega EverDrive Pro, a partir de los MP3 oficiales del original (`operation-alexandra/music/`: intro, menú y juego). Integrar el driver MSU-MD (pistas con bucle), dejar la FM como alternativa si no hay CD (misma ROM) y quizá una opción "MÚSICA: FM / CD". Se distribuye como ROM + `.cue` + pistas de audio. Los efectos siguen en FM/PSG. La música es de McKlain: incluirlo en el permiso de 4MHz.
- **Cartucho físico**: ROM de 768 KB + SRAM en placa reproducible, con carátula y manual a partir del original.
- Revisar las traducciones al francés con alguien nativo.
- Afinar de oído los timbres FM con la prueba de sonido.

## 2. Decidido (22-nov)
- La intro se queda en inglés (el texto está grabado como imagen).
- Sin música propia para el jefe ni el final (el original no la tiene).
- Salidas por los bordes de todas las pantallas: revisadas por el usuario, correctas.

## 3. Ajustes pendientes
- Limpieza: hecho el 23-nov (modos de prueba en `test.h`, fuera `TEST_DBG`/`TEST_WARPSEQ`; menús en `menus.c`). Se podría seguir partiendo `main.c` (enemigos, HUD/textos).

## 4. Mejoras MD opcionales
- Hecho (22-nov, opción MODO MD): fundidos, penumbra con el modo sombra y copos de nieve en dos capas.
- Pendiente: afinar el suavizado de sprites; parallax de verdad (necesitaría gráficos nuevos en capas).
