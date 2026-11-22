# ROADMAP - Operation Alexandra (Mega Drive)

Estado a 2026-11-22. El detalle técnico está en `HANDOFF.md`; aquí solo qué falta y en qué orden.

## Hecho (verificado en BlastEm; lo que lleva * también en consola)
Mundo de 50 pantallas*, héroe*, disparo*, todos los enemigos* (babosa, ranas, almejas, planta, torretas, disparador, pulpo, bombona), objetos y puertas*, luz (parpadeo/penumbra), nieve, tiles mortales, explosiones, jefe y pantalla final, modo depuración (START, salto entre pantallas), pantalla de título con BEST/LAST SCORE, vuelta al título al morir, sonido FM, SRAM, pausa, cristales de hielo corregidos.

## En curso
- **Sonido**: HECHO y confirmado en consola (música y efectos en FM/PSG, explosiones de gas, sin cortes entre pantallas). Falta música propia del jefe/final, FX_menu_* restantes y afinar timbres de oído.
- SRAM y pausa: CONFIRMADOS en consola (22-nov). Almeja vertical: velocidad correcta en consola.
- Bugs corregidos y confirmados en consola (22-nov): destello del jefe en el vblank, START+C ya no activa el modo dios, modo dios se reinicia por partida, G/numero de pantalla se repintan tras texto/pausa.

## Revision de codigo (22-nov), pendiente
- 50/60 Hz: HECHO (22-nov, sin probar en consola): logica a 50 pasos/s tambien en NTSC; temporizadores con los valores del original.
- Proyecto en git (rama main, commit por cada ROM confirmada en consola).
- `loadScreen` rapido: HECHO (22-nov, sin probar en consola): 5,5 -> 0,8 fotogramas por pantalla.
- Limpiar restos (SYS_disableInts en hudPut/restoreStatic/titleText, `hintN`, `sfxUpdate`, comentarios viejos); comprobar NULL de `SPR_addSprite`; textos a tabla por idioma; partir main.c; poner el proyecto en git.
- Animacion de la planta: PSEQ tiene 26 valores para 30 pasos (comprobar con el ASM).

## Pendiente del original
- Efecto del rayo: HECHO (22-nov, sin probar en consola), pantallas 33-49.
- Menu de pausa como el original: HECHO (22-nov, sin probar en consola).
- Pantalla de introducción (pantalla 1 es la primera de juego; revisar si hay intro previa).
- Probar en consola: tiles mortales y nieve (zona inferior de las pantallas 1/4/5/26 sin animar).

## Ideas nuevas (pedidas por el usuario, 2026-11-22)
- **Modo desarrollador**: agrupar lo de depuración (número de pantalla, salto de pantallas con START + dirección) tras un modo activable desde el menú, no siempre disponible.
- **Cambio de idioma** de los textos: inglés (actual), francés y español (textos del protagonista TEXTO_1..7, pantalla de título y final).
- **Menú de opciones** (en el título): idioma, modo desarrollador, volumen/música, etc.
- **Créditos finales** tras la pantalla final.

## Mejoras MD opcionales
- Suavizado afinado (sigma 70 fondo / 60 héroe), parallax, shadow/highlight, música FM.
