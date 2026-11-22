@echo off
REM Legacy entry point — el prototipo activo usa build_test.bat
cd /d "%~dp0"
echo Redirigiendo a build_test.bat (prototipo pantalla 18)...
call "%~dp0build_test.bat"
