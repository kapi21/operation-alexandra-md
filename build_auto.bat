@echo off
REM Legacy — usa el prototipo activo sin pause al final si se desea automatizar.
cd /d "%~dp0"
if not exist build\obj mkdir build\obj

sdcc -mz80 --opt-code-speed --std-sdcc99 --no-optsdcc-in-asm -Ilib\devkitsms\SMSlib\src -Isrc -c src\main_opa.c -o build\obj\main_opa.rel || exit /b 1
sdcc -mz80 --opt-code-speed --std-sdcc99 --no-optsdcc-in-asm -Ilib\devkitsms\SMSlib\src -Isrc -c src\assets_alexandra.c -o build\obj\assets_alexandra.rel || exit /b 1
sdcc -mz80 --opt-code-speed --std-sdcc99 --no-optsdcc-in-asm -Ilib\devkitsms\SMSlib\src -Isrc -c src\assets_maps.c -o build\obj\assets_maps.rel || exit /b 1
sdcc -mz80 --opt-code-speed --std-sdcc99 --no-optsdcc-in-asm -Ilib\devkitsms\SMSlib\src -Isrc -c src\map_data.c -o build\obj\map_data.rel || exit /b 1
sdcc -mz80 --opt-code-speed --std-sdcc99 --no-optsdcc-in-asm -Ilib\devkitsms\SMSlib\src -Isrc -c src\palette_bg.c -o build\obj\palette_bg.rel || exit /b 1
sdcc -mz80 --no-std-crt0 --data-loc 0xC000 lib\devkitsms\crt0\crt0_sms.rel build\obj\main_opa.rel build\obj\assets_alexandra.rel build\obj\assets_maps.rel build\obj\map_data.rel build\obj\palette_bg.rel lib\devkitsms\SMSlib\SMSlib.lib -o build\test.ihx || exit /b 1
lib\devkitsms\ihx2sms\Windows\ihx2sms.exe build\test.ihx bin\test.sms || exit /b 1
echo BUILD OK: bin\test.sms
exit /b 0
