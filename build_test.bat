@echo off
REM Build Script for OPA_SMS
cd /d "%~dp0"
echo Work Dir: %CD%

if not exist build\obj mkdir build\obj

echo 1. Compiling main...
sdcc -mz80 --opt-code-speed --std-sdcc99 --no-optsdcc-in-asm -Ilib\devkitsms\SMSlib\src -Isrc -c src\main_opa.c -o build\obj\main_opa.rel
if errorlevel 1 goto fail

echo 2. Compiling assets...
sdcc -mz80 --opt-code-speed --std-sdcc99 --no-optsdcc-in-asm -Ilib\devkitsms\SMSlib\src -Isrc -c src\assets_alexandra.c -o build\obj\assets_alexandra.rel
if errorlevel 1 goto fail

echo 2b. Compiling maps assets...
sdcc -mz80 --opt-code-speed --std-sdcc99 --no-optsdcc-in-asm -Ilib\devkitsms\SMSlib\src -Isrc -c src\assets_maps.c -o build\obj\assets_maps.rel
if errorlevel 1 goto fail

echo 2c. Compiling map data...
sdcc -mz80 --opt-code-speed --std-sdcc99 --no-optsdcc-in-asm -Ilib\devkitsms\SMSlib\src -Isrc -c src\map_data.c -o build\obj\map_data.rel
if errorlevel 1 goto fail

echo 2d. Compiling background palette...
sdcc -mz80 --opt-code-speed --std-sdcc99 --no-optsdcc-in-asm -Ilib\devkitsms\SMSlib\src -Isrc -c src\palette_bg.c -o build\obj\palette_bg.rel
if errorlevel 1 goto fail

echo 3. Linking...
sdcc -mz80 --no-std-crt0 --data-loc 0xC000 lib\devkitsms\crt0\crt0_sms.rel build\obj\main_opa.rel build\obj\assets_alexandra.rel build\obj\assets_maps.rel build\obj\map_data.rel build\obj\palette_bg.rel lib\devkitsms\SMSlib\SMSlib.lib -o build\test.ihx
if errorlevel 1 goto fail

echo 4. Converting to SMS...
lib\devkitsms\ihx2sms\Windows\ihx2sms.exe build\test.ihx bin\test.sms
if errorlevel 1 goto fail

echo.
echo BUILD SUCCESSFUL!
echo ROM: bin\test.sms
echo.
echo Attempting to launch...
if exist "bin\test.sms" start "" "bin\test.sms"

pause
exit /b 0

:fail
echo.
echo BUILD FAILED!
pause
exit /b 1
