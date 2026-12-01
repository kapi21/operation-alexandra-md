<h1 align="center">Operation Alexandra MD</h1>
<p align="center"><b>Port no oficial para Sega Mega Drive / Genesis del clásico de Amstrad CPC</b></p>

<p align="center"><b>Español</b> · <a href="README.en.md">English</a></p>

<p align="center">
  <img src="https://img.shields.io/badge/Sega-Mega_Drive_%2F_Genesis-0060A8?logo=sega&logoColor=white" alt="Sega Mega Drive / Genesis">
  <img src="https://img.shields.io/badge/Original-Amstrad_CPC-C1272D" alt="Original de Amstrad CPC">
  <img src="https://img.shields.io/badge/CPCRetroDev_2018-%F0%9F%8F%86_1.%C2%BA_premio-F5B700" alt="Primer premio CPCRetroDev 2018">
  <img src="https://img.shields.io/badge/Probado_en-consola_real-2EA44F" alt="Probado en consola real">
</p>
<p align="center">
  <img src="https://img.shields.io/badge/C-Motorola_68000-A8B9CC?logo=c&logoColor=white" alt="C para Motorola 68000">
  <img src="https://img.shields.io/badge/SGDK-2.11-1D4ED8" alt="SGDK 2.11">
  <img src="https://img.shields.io/badge/Python-herramientas-3776AB?logo=python&logoColor=white" alt="Python">
  <img src="https://img.shields.io/badge/MSU--MD-m%C3%BAsica_CD-8E44AD" alt="MSU-MD">
  <img src="https://img.shields.io/badge/Licencia-GPL_v3-blue" alt="Licencia GPL v3">
  <a href="https://github.com/kapi21/operation-alexandra-md/releases/tag/final"><img src="https://img.shields.io/badge/Descarga-versi%C3%B3n_final-success?logo=github&logoColor=white" alt="Descarga"></a>
</p>

<p align="center"><img src="docs/cover.jpg" alt="Operation Alexandra MD: carátula al estilo de Mega Drive" width="420"></p>

<p align="center">
  <img src="docs/screenshot_carga.png" alt="Pantalla de carga de la versión Mega Drive" width="400">
  <img src="docs/screenshot_titulo.png" alt="Pantalla de título de la versión Mega Drive" width="400">
</p>
<p align="center">
  <img src="docs/screenshot_juego1.png" alt="Partida en la versión Mega Drive" width="400">
  <img src="docs/screenshot_juego2.png" alt="Partida en la versión Mega Drive" width="400">
</p>

Port no oficial para **Sega Mega Drive** de *Operation Alexandra* (Amstrad CPC 64 KB, 2018), fiel al original en mecánica y datos y aprovechando el hardware de la MD (más colores, sonido FM). Se prueba en consola real con una Mega EverDrive Pro.

Es un proyecto de aficionado: no es un producto de 4MHz ni tiene relación con su *Operation Alexandra EX* para NES.

## 💾 Descarga

Página del juego en itch.io: **[kapitostes.itch.io/operation-alexandra-md](https://kapitostes.itch.io/operation-alexandra-md)**

En la [release final](https://github.com/kapi21/operation-alexandra-md/releases/tag/final):

| Archivo | Contenido |
|---|---|
| `operation-alexandra-md.bin` | ROM de 896 KB con SRAM, para Mega Drive / Genesis PAL y NTSC (cartucho flash tipo EverDrive) y emuladores |
| `operation-alexandra-md-msu.zip` | La misma ROM con la música en calidad CD para MSU-MD (Mega EverDrive Pro, Mega SD, Mega CD) |
| `operation-alexandra-md-source.zip` | Código fuente (GPL v3) |

Probado en consola PAL y NTSC, Genesis Plus GX, Kega Fusion, PicoDrive y MD.emu.

## 🎮 Características

- 🗺️ Las **50 pantallas** del original con todos sus enemigos, objetos, puertas, el jefe y el final.
- 📼 La **pantalla de carga y la intro** del disco original.
- 🎵 Música y efectos de McKlain en el **chip FM**, y en **calidad CD con MSU-MD** (opción «FUENTE MÚSICA»).
- ✨ **MODO MD** opcional: fundidos, penumbra con el modo sombra del VDP, nieve de partículas, cielo con parallax y, en el título, PRESS START BUTTON, brillo en el logo y transiciones con ondulación. Desactivado, el juego se ve como el original.
- 🧭 Extras de la versión Mega Drive: **mapa en la pausa**, **informe de la misión** con el mejor tiempo y, al terminar el juego, el **FM LAB** para retocar los timbres FM.
- 🌍 Textos en **inglés, español y francés**; tres niveles de dificultad.
- 💾 Récord, mejor tiempo y opciones guardados en la **SRAM**.

## 🕹️ Controles

| Botón | Acción |
|---|---|
| **A** | Disparar (arriba + A: vertical; arriba + lado + A: diagonal) |
| **B** | Saltar (también arriba, si la opción está activada) |
| **Abajo** | Agacharse |
| **START** | Pausa |
| **C** (en pausa) | Mapa |

Disparo y salto se pueden intercambiar en las opciones.

## 🏆 Créditos

Juego original: Javier García Navarro (@_jgnavarro), código y motor; Rafa Castillo (@Azicuetano), gráficos y diseño; John McKlain (@elmcklain), música y efectos. Ganador del **primer premio del CPCRetroDev 2018**.
Versión Mega Drive: Kapitostes, 2026.

El juego original, con su código fuente, se descarga de la web de sus autores, [4MHz](https://www.4mhz.es).

Driver **MSU-MD** de Krikzz ([krikzz/msu-md](https://github.com/krikzz/msu-md), licencia MIT, incluido en el código fuente de la release).

Código de terceros que usa el original: reproductor de música **Arkos Tracker** de Targhan (la música de la versión Mega Drive sale de un port a Python de su reproductor) y descompresor **Exomizer 2** (Metalbrain, optimizado por Antonio Villena y Urusergi; algoritmo de Magnus Lind), con el que va comprimido el juego en el disco.

Curiosidad del original: la Tommy Gun que se recoge en la pantalla 10 es un guiño de los autores a *Chicago's 30* (Topo Soft, 1988), cuyo protagonista lleva la misma metralleta Thompson.

## 📜 Licencia

**GPL v3**, como el original. Todos los derechos del juego original son de sus autores.
