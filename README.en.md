<h1 align="center">Operation Alexandra MD</h1>
<p align="center"><b>An unofficial Sega Mega Drive / Genesis port of the Amstrad CPC classic</b></p>

<p align="center"><a href="README.md">Español</a> · <b>English</b></p>

<p align="center">
  <img src="https://img.shields.io/badge/Sega-Mega_Drive_%2F_Genesis-0060A8?logo=sega&logoColor=white" alt="Sega Mega Drive / Genesis">
  <img src="https://img.shields.io/badge/Original-Amstrad_CPC-C1272D" alt="Amstrad CPC original">
  <img src="https://img.shields.io/badge/CPCRetroDev_2018-%F0%9F%8F%86_1st_prize-F5B700" alt="CPCRetroDev 2018 first prize">
  <img src="https://img.shields.io/badge/Tested_on-real_hardware-2EA44F" alt="Tested on real hardware">
</p>
<p align="center">
  <img src="https://img.shields.io/badge/C-Motorola_68000-A8B9CC?logo=c&logoColor=white" alt="C for Motorola 68000">
  <img src="https://img.shields.io/badge/SGDK-2.11-1D4ED8" alt="SGDK 2.11">
  <img src="https://img.shields.io/badge/Python-tools-3776AB?logo=python&logoColor=white" alt="Python">
  <img src="https://img.shields.io/badge/MSU--MD-CD_audio-8E44AD" alt="MSU-MD">
  <img src="https://img.shields.io/badge/License-GPL_v3-blue" alt="GPL v3 license">
  <a href="https://github.com/kapi21/operation-alexandra-md/releases/tag/final"><img src="https://img.shields.io/badge/Download-final_version-success?logo=github&logoColor=white" alt="Download"></a>
</p>

<p align="center"><img src="docs/cover.jpg" alt="Operation Alexandra MD: Mega Drive style box art" width="420"></p>

<p align="center">
  <img src="docs/screenshot_carga.png" alt="Loading screen of the Mega Drive version" width="400">
  <img src="docs/screenshot_titulo.png" alt="Title screen of the Mega Drive version" width="400">
</p>
<p align="center">
  <img src="docs/screenshot_juego1.png" alt="Gameplay in the Mega Drive version" width="400">
  <img src="docs/screenshot_juego2.png" alt="Gameplay in the Mega Drive version" width="400">
</p>

An unofficial **Sega Mega Drive / Genesis** port of *Operation Alexandra* (Amstrad CPC 64 KB, 2018). It stays faithful to the original's gameplay and data while making use of the MD hardware (more colours, FM sound). Tested on real hardware with a Mega EverDrive Pro.

This is a fan project: it is not a 4MHz product and has no relation to their *Operation Alexandra EX* for NES.

## 💾 Download

Game page on itch.io: **[kapitostes.itch.io/operation-alexandra-md](https://kapitostes.itch.io/operation-alexandra-md)**

From the [final release](https://github.com/kapi21/operation-alexandra-md/releases/tag/final):

| File | Contents |
|---|---|
| `operation-alexandra-md.bin` | 896 KB ROM with SRAM, for PAL and NTSC Mega Drive / Genesis (EverDrive-style flash cart) and emulators |
| `operation-alexandra-md-msu.zip` | The same ROM with CD-quality music for MSU-MD (Mega EverDrive Pro, Mega SD, Mega CD) |
| `operation-alexandra-md-source.zip` | Source code (GPL v3) |

Tested on PAL and NTSC hardware, Genesis Plus GX, Kega Fusion, PicoDrive and MD.emu.

## 🎮 Features

- 🗺️ All **50 screens** of the original, with every enemy, item, door, the boss and the ending.
- 📼 The **loading screen and intro** from the original disk.
- 🎵 McKlain's music and sound effects on the **FM chip**, plus **CD-quality music with MSU-MD** («MUSIC SOURCE» option).
- ✨ Optional **MD MODE**: screen fades, VDP shadow-mode lighting, particle snow, a parallax sky and, on the title screen, PRESS START BUTTON, a shine across the logo and wavy transitions. With it off, the game looks like the original.
- 🧭 Mega Drive extras: **pause map**, a **mission report** with your best time and, once you finish the game, the **FM LAB** to tweak the FM timbres.
- 🌍 Text in **English, Spanish and French**; three difficulty levels.
- 💾 High score, best time and options saved to **SRAM**.

## 🕹️ Controls

| Button | Action |
|---|---|
| **A** | Fire (Up + A: vertical; Up + side + A: diagonal) |
| **B** | Jump (also Up, if enabled in the options) |
| **Down** | Crouch |
| **START** | Pause |
| **C** (paused) | Map |

Fire and jump can be swapped in the options.

## 🏆 Credits

Original game: Javier García Navarro (@_jgnavarro), code and engine; Rafa Castillo (@Azicuetano), graphics and design; John McKlain (@elmcklain), music and sound effects. Winner of the **first prize at CPCRetroDev 2018**.
Mega Drive version: Kapitostes, 2026.

The original game, including its source code, is available from its authors' website, [4MHz](https://www.4mhz.es).

**MSU-MD** driver by Krikzz ([krikzz/msu-md](https://github.com/krikzz/msu-md), MIT license, included in the release source code).

Third-party code used by the original: the **Arkos Tracker** music player by Targhan (the Mega Drive version's music comes from a Python port of its player) and the **Exomizer 2** decompressor (Metalbrain, optimised by Antonio Villena and Urusergi; algorithm by Magnus Lind), used to compress the game on the disk.

Trivia from the original: the Tommy Gun you pick up on screen 10 is the authors' nod to *Chicago's 30* (Topo Soft, 1988), whose hero carries the same Thompson submachine gun.

## 📜 License

**GPL v3**, like the original. All rights to the original game belong to its authors.
