@echo off
rem Compila la ROM y la envia al Mega EverDrive por USB (megalink de Krikzz)
cd /d "%~dp0"
call "%~dp0build.bat"
if errorlevel 1 exit /b 1
copy /y out\rom.bin out\rom.md >nul
"%~dp0..\..\everdrive\megalink.exe" out\rom.md
