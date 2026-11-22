@echo off
set GDK=C:\SGDK
set GDK_WIN=C:\SGDK
cd /d "%~dp0"
C:\SGDK\bin\make.exe -f C:\SGDK\makefile.gen %*
if errorlevel 1 exit /b 1
rem cabecera de la ROM: fin de ROM y checksum correctos
python "%~dp0..\..\tools\fix_rom_header.py" "%~dp0out\rom.bin"
