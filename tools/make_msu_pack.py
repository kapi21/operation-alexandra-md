"""Prepara el pack MSU-MD (musica en CD) de una release: ROM .md, .cue con el mismo nombre, los tres WAV y un LEEME.
Uso (desde la raiz, sin argumentos): python tools/make_msu_pack.py 1.2
Entrada : release/operation-alexandra-md-v<ver>.bin y los MP3 oficiales de operation-alexandra/music/ (necesita ffmpeg en el PATH).
Salida  : release/msu-pack-v<ver>/ y release/operation-alexandra-md-v<ver>-msu.zip
Pistas del .cue (las usa src/sound.c, msuTrack): 1 intro (suena una vez), 2 menu (bucle en 23,04 s), 3 juego (bucle en 115,2 s).
Los WAV de menu y juego se recortan a la longitud exacta de la musica FM (64,0 s y 204,8 s) para que el bucle no tenga un silencio al final."""
import os, shutil, subprocess, sys, zipfile

ver = sys.argv[1] if len(sys.argv) > 1 else '1.2'
base = f'operation-alexandra-md-v{ver}'
rel = 'release'
rom = f'{rel}/{base}.bin'
out = f'{rel}/msu-pack-v{ver}'
MUSIC = 'operation-alexandra/music/operation-alexandra-music-'
TRACKS = [('oa-intro.wav', '01-intro', None), ('oa-menu.wav', '02-menu', 64.0), ('oa-ingame.wav', '03-ingame', 204.8)]

shutil.rmtree(out, ignore_errors=True)
os.makedirs(out)
shutil.copy(rom, f'{out}/{base}.md')
for wav, src, length in TRACKS:
    cmd = ['ffmpeg', '-v', 'error', '-y', '-i', f'{MUSIC}{src}.mp3', '-ar', '44100', '-ac', '2', '-c:a', 'pcm_s16le']
    if length: cmd += ['-t', str(length)]
    subprocess.run(cmd + [f'{out}/{wav}'], check=True)
with open(f'{out}/{base}.cue', 'w', newline='\r\n') as f:
    for i, (wav, _, _) in enumerate(TRACKS, 1):
        f.write(f'FILE "{wav}" WAVE\n  TRACK {i:02d} AUDIO\n    INDEX 01 00:00:00\n')
with open(f'{out}/LEEME - README.txt', 'w', encoding='utf-8', newline='\r\n') as f:
    f.write(f'''OPERATION ALEXANDRA - MEGA DRIVE v{ver} - PACK MSU-MD (musica en calidad CD)

ESPANOL
  Para Mega EverDrive Pro, Mega SD y otros equipos con MSU-MD.
  1. Copia TODOS estos archivos juntos a la misma carpeta de la tarjeta SD:
       {base}.md, {base}.cue, oa-intro.wav, oa-menu.wav, oa-ingame.wav
  2. Lanza {base}.md. El .cue debe llamarse igual que la ROM (si renombras una, renombra la otra).
  3. En OPCIONES hay "FUENTE MUSICA": CD (por defecto si hay MSU-MD) o FM. Sin los WAV o sin MSU-MD el juego suena en FM como siempre.
  Los efectos de sonido siguen siendo FM/PSG. La musica es de John McKlain (@elmcklain), la del juego original.

ENGLISH
  For Mega EverDrive Pro, Mega SD and other MSU-MD devices.
  1. Copy ALL these files together into the same folder on the SD card:
       {base}.md, {base}.cue, oa-intro.wav, oa-menu.wav, oa-ingame.wav
  2. Run {base}.md. The .cue must have the same name as the ROM (rename both if you rename one).
  3. The OPTIONS menu has "MUSIC SOURCE": CD (default when MSU-MD is present) or FM. Without the WAV files or without MSU-MD the game plays
     its FM music as usual. Sound effects stay FM/PSG. Music by John McKlain (@elmcklain), from the original game.

Driver MSU-MD: Krikzz (https://github.com/krikzz/msu-md, licencia MIT / MIT license).
Licencia del juego: GPL v3 / Game license: GPL v3.
''')
zp = f'{rel}/{base}-msu.zip'
if os.path.exists(zp): os.remove(zp)
with zipfile.ZipFile(zp, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for n in sorted(os.listdir(out)): z.write(f'{out}/{n}', f'{base}-msu/{n}')
print('pack:', zp, round(os.path.getsize(zp) / 1e6, 1), 'MB')
