OPERATION ALEXANDRA - MEGA DRIVE VERSION  (version final)
=========================================================

Port no oficial para Sega Mega Drive / Genesis de "Operation Alexandra" (Amstrad CPC, 2018),
hecho a partir del codigo fuente publicado por sus autores con licencia GPL v3.

Juego original (4MHz, CPCRetroDev 2018)
  Programa ............ JGNavarro (@_jgnavarro)
  Graficos y diseno ... Azicuetano (@Azicuetano)
  Musica y efectos .... McKlain (@elmcklain)
  Pruebas ............. Blackmores, JGonza, Metr81, Pomez666

Version Mega Drive: Kapitostes, 2026.

Codigo de terceros del original: reproductor Arkos Tracker de Targhan (la musica sale de un
port a Python de su reproductor) y descompresor Exomizer 2 (Metalbrain, optimizado por Antonio
Villena y Urusergi; algoritmo de Magnus Lind). La Tommy Gun es un guino de los autores a
"Chicago's 30" (Topo Soft, 1988).


ARCHIVO
  operation-alexandra-md.bin  -  ROM de 896 KB con SRAM (guarda el record y las opciones).
  Funciona en Mega Drive / Genesis PAL y NTSC (cartucho flash tipo EverDrive) y en emuladores.
  Probado en consola PAL y NTSC (Mega EverDrive Pro), Genesis Plus GX, Kega Fusion, PicoDrive
  y MD.emu (en este ultimo la musica suena mas aguda que en la consola).
  En una EverDrive, vuelve a su menu con RESET antes de apagar para que se guarde la SRAM.


MUSICA EN CALIDAD CD (MSU-MD)
  operation-alexandra-md-msu.zip contiene la misma ROM (.md), un .cue y tres WAV con la musica
  original de McKlain, para Mega EverDrive Pro, Mega SD y equipos con MSU-MD. Copia todo junto a la
  misma carpeta de la tarjeta SD y lanza el .md (el .cue debe llamarse igual que la ROM). En OPCIONES,
  "FUENTE MUSICA" elige CD o FM; sin MSU-MD o sin los WAV el juego suena en FM como siempre. Los
  efectos siguen siendo FM/PSG. Driver MSU-MD de Krikzz (licencia MIT).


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
  prueba de sonido, ver la intro y borrar el record. Al terminar el juego aparece ademas
  FM LAB, un taller para retocar los timbres FM de la musica y los efectos.

  MODO MD (desactivado por defecto; el juego es entonces como el original):
  fundidos de pantalla, penumbra con el modo sombra de la Mega Drive, nieve con particulas,
  y en las pantallas de nieve un cielo con montanas y nubes que avanzan con el viento.
  En el titulo: PRESS START BUTTON, un brillo que recorre el logo y transiciones con ondulacion
  al entrar y salir de las opciones y los creditos.


QUE INCLUYE
  Las 50 pantallas, todos los enemigos, objetos, puertas, jefe y final del original;
  la pantalla de carga y la intro del disco original; musica y efectos de McKlain en el
  chip FM; efectos de luz, nieve y rayo; creditos finales con presentacion de personajes.

  Novedades de la version Mega Drive: mapa en la pausa (boton C) e informe de la mision al
  acabar o al morir (tiempo, enemigos abatidos, objetos, zonas exploradas) con el mejor
  tiempo guardado en la SRAM.


CAMBIOS
  Final Version definitiva: el juego ya no muestra numero de version; logo de Kapitostes en la
        pantalla de carga y en los creditos; en las opciones ya no sale el logo de 4MHz. Al encender, KAPITOSTES PRESENTS y
        ORIGINAL GAME BY 4MHZ. MODO MD en el titulo: PRESS START BUTTON, brillo en el logo y
        ondulacion al entrar y salir de opciones y creditos. FM LAB al terminar el juego.
        Arreglado un parpadeo de los textos de las opciones al mover el cursor. En el titulo,
        MD VERSION KAPITOSTES 2026 bajo COPYRIGHT 2018, con fondo negro (sin restos del logo
        de 4MHz en las opciones).
  v1.4MODO MD: en las pantallas de nieve el cielo lleva montanas y nubes que avanzan con el
        viento. Musica en CD mas baja respecto a los efectos; cambiar CD/FM en las opciones se
        oye al momento. Arreglada una linea amarilla en el temblor del jefe.
  v1.3  "MD" junto al logo en la pantalla de carga y en el titulo; en espanol y frances el
        marcador dice SALUD / SANTE; arreglado un leve parpadeo del menu del titulo en espanol.
  v1.2  Version con musica en calidad CD (MSU-MD): intro, menu y juego a partir de la musica original;
        opcion FUENTE MUSICA (CD / FM) en las opciones. Sin MSU-MD, igual que la v1.1.
  v1.1  Timbres de musica y efectos afinados de oido en consola (menos chillones). Creditos
        de terceros (Arkos Tracker y Chicago's 30) en el rodillo final.
  v1.0  Mapa en la pausa, informe de la mision y mejor tiempo; arreglado el escenario que
        se veia detras del marcador en algunas pantallas.
  v0.9  Primera version publica.


LICENCIA
  GPL v3, como el juego original. Todos los derechos del juego original son de sus autores.


----------------------------------------------------------------------------------------
ENGLISH

Unofficial Sega Mega Drive / Genesis port of "Operation Alexandra" (Amstrad CPC, 2018, by 4MHz),
built from the authors' GPL v3 source code. Original game by JGNavarro (code),
Azicuetano (graphics and design) and McKlain (music). Mega Drive version by Kapitostes, 2026.
Third-party code in the original: Arkos Tracker player by Targhan (the music comes from a Python port of
it) and Exomizer 2 decompressor (Metalbrain, optimized by Antonio Villena and Urusergi; algorithm by
Magnus Lind). The Tommy Gun is a nod to "Chicago's 30" (Topo Soft, 1988).

Controls: A fire, B jump (also Up, optional), Down crouch, START pause, C in pause = map. Fire/jump can be
swapped in the options. Options: language (EN/ES/FR), music and sound volume, difficulty,
buttons, MD MODE (screen fades, hardware shadow lighting, particle snow, mountains and wind-driven
clouds on the snowy screens; off by default),
sound test, watch intro, clear record. Saves record, options and best time to SRAM.
CD-quality music (MSU-MD): the zip has the same ROM plus a .cue and three WAV files with McKlain's original
music, for Mega EverDrive Pro, Mega SD and other MSU-MD devices. Copy everything into the same SD folder and run
the .md (the .cue must be named like the ROM). OPTIONS > MUSIC SOURCE selects CD or FM; without MSU-MD or the WAV files
the game plays FM as usual. MSU-MD driver by Krikzz (MIT license).
MD extras: pause map (visited areas) and a mission report at the end (time, kills, items,
areas explored). MD MODE on the title screen: PRESS START BUTTON, a shine across the logo and wavy
transitions. Finishing the game unlocks FM LAB in the options (an FM timbre editor). Tested on PAL and NTSC hardware, Genesis Plus GX, Kega Fusion, PicoDrive, MD.emu.
