OPERATION ALEXANDRA - MEGA DRIVE VERSION  v1.1
==============================================

Port para Sega Mega Drive / Genesis de "Operation Alexandra" (Amstrad CPC, 2018),
hecho a partir del codigo fuente publicado por sus autores con licencia GPL v3.

Juego original (4MHz, CPCRetroDev 2018)
  Programa ............ JGNavarro (@_jgnavarro)
  Graficos y diseno ... Azicuetano (@Azicuetano)
  Musica y efectos .... McKlain (@elmcklain)
  Pruebas ............. Blackmores, JGonza, Metr81, Pomez666

Version Mega Drive: Kapitostes, 2026.


ARCHIVO
  operation-alexandra-md-v1.1.bin  -  ROM de 768 KB con SRAM (guarda el record y las opciones).
  Funciona en Mega Drive / Genesis PAL y NTSC (cartucho flash tipo EverDrive) y en emuladores.
  Probado en consola PAL y NTSC (Mega EverDrive Pro), Genesis Plus GX, Kega Fusion, PicoDrive
  y MD.emu (en este ultimo la musica suena mas aguda que en la consola).
  En una EverDrive, vuelve a su menu con RESET antes de apagar para que se guarde la SRAM.


CONTROLES
  A ........... disparar
  B ........... saltar (tambien arriba, si la opcion esta activada)
  Abajo ....... agacharse
  Arriba + A .. disparar en vertical; arriba + lado + A: en diagonal
  START ....... pausa (CONTINUAR / SALIR)
  C en pausa .. mapa: las zonas visitadas y donde estas
  Disparo y salto se pueden intercambiar en las opciones.


MENU DEL TITULO
  START GAME / OPTIONS / CREDITS
  Opciones: idioma (ingles, espanol, frances), volumen de musica y efectos, dificultad
  (facil, normal = la del original, dificil), botones, arriba = saltar, MODO MD,
  prueba de sonido, ver la intro y borrar el record.

  MODO MD (desactivado por defecto; el juego es entonces como el original):
  fundidos de pantalla, penumbra con el modo sombra de la Mega Drive y nieve con particulas.


QUE INCLUYE
  Las 50 pantallas, todos los enemigos, objetos, puertas, jefe y final del original;
  la pantalla de carga y la intro del disco original; musica y efectos de McKlain en el
  chip FM; efectos de luz, nieve y rayo; creditos finales con presentacion de personajes.

  Novedades de la version Mega Drive: mapa en la pausa (boton C) e informe de la mision al
  acabar o al morir (tiempo, enemigos abatidos, objetos, zonas exploradas) con el mejor
  tiempo guardado en la SRAM.


CAMBIOS
  v1.1  Timbres de musica y efectos afinados de oido en consola (menos chillones). Taller de
        timbres secreto en el titulo (izq izq der der arriba abajo arriba abajo B A) para
        ajustarlos y guardarlos en la SRAM.
  v1.0  Mapa en la pausa, informe de la mision y mejor tiempo; arreglado el escenario que
        se veia detras del marcador en algunas pantallas.
  v0.9  Primera version publica.


LICENCIA
  GPL v3, como el juego original. Todos los derechos del juego original son de sus autores.


----------------------------------------------------------------------------------------
ENGLISH

Sega Mega Drive / Genesis port of "Operation Alexandra" (Amstrad CPC, 2018, by 4MHz),
built from the authors' GPL v3 source code. Original game by JGNavarro (code),
Azicuetano (graphics and design) and McKlain (music). Mega Drive version by Kapitostes, 2026.

Controls: A fire, B jump (also Up, optional), Down crouch, START pause, C in pause = map. Fire/jump can be
swapped in the options. Options: language (EN/ES/FR), music and sound volume, difficulty,
buttons, MD MODE (screen fades, hardware shadow lighting, particle snow; off by default),
sound test, watch intro, clear record. Saves record, options and best time to SRAM.
MD extras: pause map (visited areas) and a mission report at the end (time, kills, items,
areas explored). Tested on PAL and NTSC hardware, Genesis Plus GX, Kega Fusion, PicoDrive, MD.emu.
