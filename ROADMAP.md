# ROADMAP - Operation Alexandra (Mega Drive)

Revisado el 2026-11-23. Versión actual: **v1.4** (`release/operation-alexandra-md-v1.4.bin` + pack MSU-MD). El detalle técnico está en [HANDOFF.md](HANDOFF.md).

## Hecho y confirmado en consola
Pantalla de carga e intro del original · título con BEST/LAST SCORE y "MD VERSION KAPITOSTES 2026" · 50 pantallas con su navegación · héroe, salto, disparo corto/largo en 3 direcciones · todos los enemigos (babosa, ranas, almejas, disparador, planta, torretas, pulpos, bombona) · objetos, puertas y sus cadenas (gasolina, válvula, bombona) · textos del protagonista · luz, nieve y rayo · tiles mortales · jefe y pantalla final · muerte y GAME OVER · pausa como el original · puntuación máxima en SRAM · música y efectos en FM · ritmo de 50 Hz en PAL y NTSC · cambio de pantalla rápido · textos en inglés, español y francés · menú del título, opciones guardadas en SRAM y créditos · presentación de personajes y rodillo final · MODO MD (fundidos, penumbra con sombra del VDP, nieve de copos en tres capas) · sonidos nuevos de disparo y puerta · enemigos `_IZQ` arrancando como el original · **mapa en la pausa** (C) · **informe de la misión** con mejor tiempo en SRAM · escenario oculto bajo el HUD.

## Releases
- **v1.4** (23-nov): MODO MD con cielo de montañas y nubes en las pantallas de nieve; música en CD más baja respecto a los efectos; arreglada una línea amarilla en el temblor del jefe; el cambio CD/FM se oye al momento y un RESET corta la pista del CD; código partido en módulos.
- **v1.3** (23-nov): «MD» junto al logo en la pantalla de carga y en el título; HUD con SALUD / SANTÉ en español y francés; arreglado el parpadeo del menú del título en español.
- **v1.2** (23-nov): música en calidad CD con MSU-MD (intro, menú y juego) y opción FUENTE MÚSICA CD / FM; sin MSU-MD igual que la v1.1. Probada en la Mega EverDrive Pro: intro, menú (con su bucle) y juego en CD, y la opción (menú e intro confirmados el 23-nov, después de publicar).
- **v1.1** (23-nov): timbres FM afinados de oído y créditos de terceros en el rodillo final.
- **v1.0** (23-nov): mapa en la pausa, informe de la misión, arreglo del HUD. Probada en consola PAL y NTSC, Genesis Plus GX y Kega Fusion (perfecto), PicoDrive (bien) y MD.emu 1.5.58 (bien, pero la música suena más aguda; seguramente no imita el filtro de paso bajo de la consola, sin investigar).
- **v0.9** (22-nov): primera release.

## Ideas para después (por orden de interés)
- ~~**Versión MSU-MD**~~ hecha en la v1.2 (queda abajo lo que se pensó al principio): (preguntado el 22-nov): música en calidad CD con el Mega CD o una Mega EverDrive Pro, a partir de los MP3 oficiales del original (`operation-alexandra/music/`: intro, menú y juego). Integrar el driver MSU-MD (pistas con bucle), dejar la FM como alternativa si no hay CD (misma ROM) y quizá una opción "MÚSICA: FM / CD". Se distribuye como ROM + `.cue` + pistas de audio. Los efectos siguen en FM/PSG. La música es de McKlain: incluirlo en el permiso de 4MHz.
- **Cartucho físico**: ROM de 768 KB + SRAM en placa reproducible, con carátula y manual a partir del original.
- Revisar las traducciones al francés con alguien nativo.
- Mirar por qué la música suena aguda en MD.emu (opcional: en consola y en los demás emuladores va bien).
- **Publicar**: pendiente de la respuesta de 4MHz al permiso (enviado el 22-nov; sin respuesta el 23-nov). 4MHz prepara su OA EX para NES (Kickstarter, lanzamiento previsto en Q1 2027); confirmar con 4MHz si la GPL v3 cubre también la música de McKlain (el código es GPL v3 según sus autores).
- **GitHub y licencia**: hecho el 23-nov (`LICENSE` GPL v3, releases antiguas borradas, zip de código fuente en v1.4). Pendiente decidir si el repo pasa a público (el zip sigue sirviendo mientras sea privado).
- ~~Afinar de oído los timbres FM~~: hecho el 23-nov (publicado en la v1.1).

## 2. Decidido (22 y 23-nov)
- La intro se queda en inglés (el texto está grabado como imagen).
- Sin música propia para el jefe ni el final (el original no la tiene).
- Salidas por los bordes de todas las pantallas: revisadas por el usuario, correctas.
- Mapa (23-nov): se abre con C dentro de la pausa (la pausa sigue como la del original) y las pantallas sin visitar no se ven.
- Informe de la misión (23-nov): también al morir; el mejor tiempo solo cuenta al terminar el juego.

## 3. Ajustes pendientes
- **Puntos sueltos en el fundido del título al juego con MODO MD** (en consola, no en emuladores): unos pocos píxeles como interferencias en el negro. Parecen puntos de la CRAM (cambiar la paleta con el haz dibujando); pasar todas las escrituras de paleta al vblank (`palSafe`, v1.4) no lo arregló. Pendiente de revisar: mirar qué más toca el VDP en ese momento (DMA de tiles o del HUD con la pantalla apagada, `SPR_update`, la DMA de la música) y si pasa también en otros fundidos.
- Limpieza: hecho el 23-nov (modos de prueba en `test.h`; menús en `menus.c`; en la v1.4 `main.c` partido en `hud.c`, `mdfx.c`, `save.c` y `pausemap.c`; después, enemigos en `enemies.c` y jefe en `boss.c`).

## 4. Mejoras MD opcionales
- Hecho (22-nov, opción MODO MD): fundidos, penumbra con el modo sombra y copos de nieve en dos capas.
- Hecho (v1.4): cielo con montañas y nubes en las pantallas de nieve. Confirmado en consola el 23-nov (montañas fijas y nubes con el viento, por decisión del usuario). El contorno suavizado de los sprites se probó y se quitó (no gustó).

## 5. Otras ideas (aparcadas el 23-nov, sin prioridad)
- **Iconos en el mapa** de la pausa para los objetos clave (lata, válvula, Tommy Gun).
- **Continuar** al morir desde la última pantalla con los objetos (quizá solo en fácil; el original da una sola vida).
- **Parallax en más pantallas**: las demás no tienen cielo, así que habría que dibujar fondos nuevos.
