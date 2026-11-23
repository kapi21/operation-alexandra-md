# Operation Alexandra — remake para Mega Drive

<p align="center"><img src="docs/cover.jpg" alt="Operation Alexandra: póster con la portada oficial y capturas del juego" width="420"></p>

Remake para **Sega Mega Drive** de *Operation Alexandra* (Amstrad CPC 64 KB, 2018), fiel al original en mecánica y datos y aprovechando el hardware de la MD (más colores, sonido FM). Se prueba en consola real con una Mega EverDrive Pro.

- **[HANDOFF.md](HANDOFF.md)**: cómo está hecho, cómo compilar y probar.
- **[ROADMAP.md](ROADMAP.md)**: qué falta.

## Compilar

Requiere SGDK 2.11 en `C:\SGDK`. Desde PowerShell:

```powershell
.\ports\md\build.bat      # ROM en ports\md\out\rom.bin
.\ports\md\deploy.bat     # compila y envía a la EverDrive por USB
```

Los datos de `ports/md/src/*_data.c` se generan con los scripts de `tools/` (Python 3.11 + numpy + Pillow + z80) a partir del juego original en `operation-alexandra/`.

## Estructura

```
operation-alexandra/   juego original: código ASM, gráficos, música, disco y documentos
ports/md/              remake de Mega Drive (SGDK)
tools/                 conversores del original a datos de Mega Drive
docs/                  documentación del original y capturas
everdrive/             scripts para enviar la ROM a la Mega EverDrive
archive/               cartucho .cpr original (referencia)
```

## Créditos

Juego original: Javier García Navarro (@_jgnavarro), código y motor; Rafa Castillo (@Azicuetano), gráficos y diseño; John McKlain (@elmcklain), música y efectos.
Versión Mega Drive: Kapitostes, 2026.

Licencia: **GPL v3**, como el original.
