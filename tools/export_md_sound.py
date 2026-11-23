"""Sonido del original (Arkos Tracker 1 / AY) -> PSG SN76489 de la Mega Drive.  Genera ports/md/src/sound_data.c/.h
Ejecuta el reproductor del original (tools/arkos.py) fotograma a fotograma (50 Hz) y convierte los registros del AY a
registros ya "prerenderizados": musica en PSG, 7 bytes por fotograma (3 tonos de 2 bytes + ruido de 1 byte); efectos en FM (YM2612),
4 bytes por fotograma: frecuencia FM u16 (bits 11-13 bloque, 0-10 F-number), nivel TL (0 = max, 127 = silencio) y ruido PSG (1 byte).
  tono (u16): bits 0-9 periodo SN (1..1023), bits 10-13 atenuacion (0 = maximo, 15 = silencio)
  ruido (u8): bits 0-1 frecuencia (0 alta, 1 media, 2 baja), bit 2 = 1 ruido blanco, bits 4-7 atenuacion (15 = sin ruido)
Uso (raiz): py -3.11 tools/export_md_sound.py
"""
import os, re, sys
sys.path.insert(0, os.path.dirname(__file__))
import arkos

BASE = "operation-alexandra/project/"
RATIO = 3579545 / 32 / (1000000 / 16)          # periodo SN = periodo AY * RATIO (AY de la CPC a 1 MHz, PSG a 3,58 MHz)

def att_of(v):                                  # volumen AY 0..15 (~3 dB/paso) -> atenuacion SN (2 dB/paso)
    if v <= 0: return 15
    return min(15, round((15 - min(v, 15)) * 1.5))

def tone_of(R, vol, ch):
    on = not (R[7] >> ch) & 1
    p = R[2 * ch] | (R[2 * ch + 1] << 8)
    if not on or vol[ch] <= 0 or p <= 2: return 0xF << 10 | 1      # sin tono (periodos <=2 = ultrasonido)
    n = round(p * RATIO)
    while n > 1023: n = (n + 1) // 2           # fuera de rango por debajo de 109 Hz: una octava mas aguda
    return (att_of(vol[ch]) << 10) | max(1, n)

def noise_of(R, vol):
    best = 0
    for ch in range(3):
        if not (R[7] >> (3 + ch)) & 1 and vol[ch] > 0: best = max(best, vol[ch])
    if not best: return 0xF0
    p = max(1, R[6] & 31)
    f = 62500 / p                               # Hz
    rate = 0 if f >= 5200 else 1 if f >= 2600 else 2
    return (att_of(best) << 4) | 4 | rate

def render(p, frames):
    rows = []
    for _ in range(frames):
        r = p.frame()
        rows.append((r, list(p.vol)))
    return rows

YM_CLOCK = 7670453
def fm_freq(period):                            # periodo AY -> (bloque<<11 | fnum) del YM2612
    f = min(62500 / period, 9000.0)
    base = 144 * f * (1 << 20) / YM_CLOCK
    for b in range(8):
        fn = base / (2 ** (b - 1))
        if fn < 2048: return (b << 11) | max(1, int(round(fn)))
    return (7 << 11) | 2047

MUSIC_TL_BASE = 10                              # la musica algo mas baja que los efectos (TL base 6)
def music(name):
    """Musica en FM (YM2612): 10 bytes por fotograma = 3 canales x (freq u16, TL | 0x80 si hay que re-disparar la nota) + ruido PSG (1 byte)."""
    sg = arkos.load(BASE + "musica/" + name)
    p = arkos.Player(sg); p.init_music()
    out = []; loop_start = None
    while True:
        r = p.frame()
        if p.song_loops == 1 and loop_start is None: loop_start = len(out)
        if p.song_loops == 2: break
        out.append((r, list(p.vol)))
        if len(out) > 20000: raise RuntimeError("la cancion no cierra el bucle")
    data, n = music_rows(out)
    return data, n, loop_start

def music_rows(out):
    """Filas (registros AY, volumen de cada canal) a 50 Hz -> flujo FM de 10 bytes por fotograma (lo usa tambien la intro)."""
    data = bytearray()
    last_fr = [fm_freq(300)] * 3; prev_v = [0, 0, 0]
    for r, vol in out:
        for ch in range(3):
            per = r[2 * ch] | (r[2 * ch + 1] << 8)
            on = not (r[7] >> ch) & 1 and vol[ch] > 0 and per > 7
            if on:
                last_fr[ch] = fm_freq(per)
                tl = max(0, min(126, (15 - min(vol[ch], 15)) * 4 + MUSIC_TL_BASE))
                retrig = prev_v[ch] == 0 or vol[ch] >= prev_v[ch] + 3
                prev_v[ch] = vol[ch]
            else:
                tl = 127; retrig = False; prev_v[ch] = 0
            data += bytes((last_fr[ch] & 255, last_fr[ch] >> 8, tl | (0x80 if retrig else 0)))
        data.append(noise_of(r, vol))
    return data, len(out)

def parse_sonidos():
    src = open(BASE + "H Data.asm", encoding="latin-1").read()
    body = src.split("SONIDOS", 1)[1]
    out = []
    for line in body.splitlines():
        m = re.match(r"\s*db\s+(\d+)\s*,\s*%(\d+)\s*OR\s*(\d+)", line, re.I)
        if m: out.append((int(m.group(1)), int(m.group(2), 2) >> 6, int(m.group(3))))
        elif out and line.strip() == "": break
    return out

FX_EXTRA_ATT = {5: 3, 6: 3, 17: -5, 13: -2, 14: -2}   # disparos enemigos: 3 pasos (~6 dB) menos; texto del HUD (17) mucho mas alto (quedaba tapado por la musica); coger/usar objeto algo mas alto

def fm_tl(vol, extra_att):                      # volumen AY (3 dB/paso) -> TL (0,75 dB/paso); extra_att en pasos de 2 dB del PSG
    if vol <= 0: return 127
    return max(0, min(126, (15 - min(vol, 15)) * 4 + 6 + extra_att * 3))

def fx_streams_fm():
    sg = arkos.load(BASE + "musica/ER-FX.bin")
    res = []
    for note, ch, ins in parse_sonidos():
        i = len(res); extra = FX_EXTRA_ATT.get(i, 0)
        p = arkos.Player(sg); p.init_sfx(); p.sfx_play(ch, ins, 15, note)
        data = bytearray(); n = 0
        while p.sfx[ch]['instr'] and n < 600:
            r = p.frame(); vol = list(p.vol); n += 1
            per = r[2 * ch] | (r[2 * ch + 1] << 8)
            tone_on = not (r[7] >> ch) & 1 and vol[ch] > 0 and per > 7
            fr = fm_freq(per) if tone_on else (data[-4] | (data[-3] << 8) if data else fm_freq(300))
            tl = fm_tl(vol[ch], extra) if tone_on else 127
            nz = noise_of(r, vol)
            if (nz >> 4) != 15: nz = (max(0, min(15, (nz >> 4) + extra)) << 4) | (nz & 15)
            data += bytes((fr & 255, fr >> 8, tl, nz))
        res.append((ch, n, data))
    return res

def synth_boom(frames, f0, f1, tl0, tl1, att0, hold, seed):
    """Explosion de GAS sintetizada (no esta en el original): casi todo ruido blanco con estallido inicial al maximo, rugido que se mantiene
    `hold` fotogramas con chisporroteo (volumen y frecuencia del ruido irregulares) y luego se apaga; debajo, un retumbo FM grave que casi no
    cambia de tono (f0 -> f1 Hz, rango corto: un barrido grande suena a laser) y un golpe seco en los 2 primeros fotogramas."""
    import random
    rng = random.Random(seed)
    data = bytearray()
    for t in range(frames):
        k = t / (frames - 1)
        f = 140 if t < 2 else f0 + (f1 - f0) * k
        fr = fm_freq(62500 / f)
        tl = int(round(tl0 + (tl1 - tl0) * k ** 1.3)) if t >= 2 else 0
        if t < hold: base = att0 + 1.5 * (t / hold)                       # estallido y rugido
        else: base = att0 + 1.5 + (15 - att0 - 1.5) * ((t - hold) / (frames - 1 - hold)) ** 1.1
        att = int(round(base + (rng.choice((0, 0, 1, 2, 3)) if t >= 2 else 0)))   # chisporroteo
        if t >= frames - 3: att = 15
        rate = 0 if t < 3 else (rng.choice((1, 1, 2, 2, 0)) if t < hold + 6 else 2)
        nz = 0xF0 if att >= 15 else (att << 4) | 4 | rate
        data += bytes((fr & 255, fr >> 8, min(126, tl), nz))
    return data

def nz_byte(att, rate):                         # ruido PSG: atenuacion 0..15 (15 = sin ruido), rate 0 agudo / 1 medio / 2 grave
    att = max(0, min(15, int(round(att))))
    return 0xF0 if att >= 15 else (att << 4) | 4 | rate

def hz(f): return fm_freq(62500 / max(20.0, f))

def synth_shot(kind, long=False):
    """Disparo del heroe (pedido del usuario: que suene mas a arma). Golpe seco de ruido blanco con ataque al maximo y cola corta
    + un 'chasquido' FM grave que cae de tono. A: pistola seca; B: fusil (mas cuerpo y cola); C: golpe con mucho grave.
    El largo (Tommy Gun) alarga la cola 3 fotogramas."""
    n, f0, f1, tl0, tail, rates = {'A': (7, 160, 70, 6, 4, (0, 0, 1, 1, 2, 2, 2)),
                                   'B': (11, 120, 45, 2, 7, (0, 0, 1, 1, 1, 2, 2, 2, 2, 2, 2)),
                                   'C': (9, 200, 40, 0, 5, (0, 1, 1, 2, 2, 2, 2, 2, 2))}[kind]
    if long: n += 3; rates = rates + (2, 2, 2)
    data = bytearray()
    for t in range(n):
        k = t / (n - 1)
        fr = hz(f0 + (f1 - f0) * min(1.0, t / 3))
        tl = 127 if t > 4 else int(tl0 + t * 18)                      # el chasquido FM solo los 4-5 primeros fotogramas
        att = 0 if t < 2 else 2 + (13 * ((t - 2) / max(1, n - 3)) ** 0.8) # golpe al maximo y cola que se apaga
        if t >= n - 1: att = 15
        data += bytes((fr & 255, fr >> 8, min(127, tl), nz_byte(att, rates[min(t, len(rates) - 1)])))
    return data

def synth_door(kind):
    """Puerta automatica (openDoor sube la puerta 5 tiles x 8 fotogramas = 40): motor/neumatica y golpe al final (fotograma 40).
    A: motor electrico (zumbido FM grave que sube de tono) + siseo suave; B: neumatica (siseo de ruido que se va apagando, sin tono);
    C: servo (tono que sube a pulsos de 4 fotogramas, como un motor paso a paso)."""
    data = bytearray()
    for t in range(48):
        if t < 40:
            k = t / 39
            if kind == 'A': f, tl, att, rate = 70 + 50 * k, 16, 9, 2
            elif kind == 'B': f, tl, att, rate = 60, 127, 3 + 6 * k, 0 if t < 20 else 1
            else: f, tl, att, rate = 90 + 70 * k, (14 if (t // 4) % 2 == 0 else 30), 12, 2
            if t < 2 and kind != 'B': tl = 6                                # arranque
        else:                                                               # golpe de tope: ruido grave al maximo + FM grave que cae
            u = t - 40
            f, tl, att, rate = 55 - 4 * u, (0 if u < 3 else 127), 0 + 2 * u, 2
            if u == 7: att = 15
        fr = hz(f)
        data += bytes((fr & 255, fr >> 8, min(127, int(tl)), nz_byte(att, rate)))
    return data

# elegidos de oido por el usuario en la consola (22-nov) entre 3 variantes de cada uno: disparo normal = A (pistola seca),
# disparo largo de la Tommy Gun = B (fusil), puerta = A (motor electrico). Poner SHOW_VARIANTS = True para volver a oirlas todas
# en la prueba de sonido (van al final de la lista de efectos).
CHOSEN_SHOT, CHOSEN_SHOT_L, CHOSEN_DOOR = 'A', 'B', 'A'
SHOW_VARIANTS = False
SHOT_VARIANTS, DOOR_VARIANTS = "ABC", "ABC"
FX_SHOT, FX_SHOT_L, FX_DOOR = 0, 19, 12
# parche FM de cada efecto (antes estaba fijo en sound.c): 0 lead, 1 grave metalico, 2 campana
FX_PATCH = [0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 1, 2, 2, 0, 0, 0, 0, 0, 1]

BOOMS = {3: (30, 70, 55, 14, 80, 0, 12, 3),               # explosion pequena (babosa, rana, disparador)
         4: (56, 60, 40, 8, 85, 0, 24, 4),                # explosion grande (almeja, planta, torreta, pulpo, bombona)
         20: (96, 50, 32, 4, 90, 0, 44, 5)}               # muerte del heroe (se toca junto a la grande)

def fx_streams():
    sg = arkos.load(BASE + "musica/ER-FX.bin")
    res = []
    for note, ch, ins in parse_sonidos():
        p = arkos.Player(sg); p.init_sfx(); p.sfx_play(ch, ins, 15, note)
        data = bytearray(); n = 0
        while p.sfx[ch]['instr'] and n < 600:
            r = p.frame(); vol = list(p.vol)
            t = tone_of(r, vol, ch); nz = noise_of(r, vol); n += 1
            extra = FX_EXTRA_ATT.get(len(res), 0)
            if extra:
                a = max(0, min(15, ((t >> 10) & 15) + extra)) if ((t >> 10) & 15) != 15 else 15
                t = (t & 0x3FF) | (a << 10)
                if (nz >> 4) != 15: nz = (max(0, min(15, (nz >> 4) + extra)) << 4) | (nz & 15)
            data += bytes((t & 255, t >> 8)); data.append(nz)
        res.append((ch, n, data))
    return res

def carr(name, data, typ="u8"):
    return f"const {typ} {name}[{len(data)}] = {{" + ",".join(str(b) for b in data) + "};\n"

SONG_PATCH = {'menu': '4,3,5', 'ingame': '5,6,4'}     # parches de musica (3 y 6 bajo, 4 lead, 5 pad; el 6 es el bajo del juego con coro) por canal AY: el canal 1 es siempre el bajo

def main():
    fx = fx_streams_fm()
    for i, (n, f0, f1, tl0, tl1, a0, hold, seed) in sorted(BOOMS.items()):
        d = synth_boom(n, f0, f1, tl0, tl1, a0, hold, seed)
        if i < len(fx): fx[i] = (fx[i][0], n, d)
        else: fx.append((0, n, d))
    # disparo del heroe y puerta automatica: sintetizados (la version elegida) + todas las variantes al final para la prueba de sonido
    s = synth_shot(CHOSEN_SHOT); fx[FX_SHOT] = (fx[FX_SHOT][0], len(s) // 4, s)
    s = synth_shot(CHOSEN_SHOT_L); fx[FX_SHOT_L] = (fx[FX_SHOT_L][0], len(s) // 4, s)
    s = synth_door(CHOSEN_DOOR); fx[FX_DOOR] = (fx[FX_DOOR][0], len(s) // 4, s)
    patch = list(FX_PATCH)
    patch[FX_SHOT] = patch[FX_SHOT_L] = 1; patch[FX_DOOR] = 1
    if SHOW_VARIANTS:
        for v in SHOT_VARIANTS: s = synth_shot(v); fx.append((0, len(s) // 4, s)); patch.append(1)
        for v in DOOR_VARIANTS: s = synth_door(v); fx.append((0, len(s) // 4, s)); patch.append(1)
    h = open("ports/md/src/sound_data.h", "w"); c = open("ports/md/src/sound_data.c", "w")
    h.write("#ifndef SOUND_DATA_H\n#define SOUND_DATA_H\n#include <genesis.h>\n"
            "// Generado por tools/export_md_sound.py. Musica: 7 bytes por fotograma (3 tonos u16 + ruido u8); efectos: 3 bytes (tono u16 del canal + ruido u8)\n"
            "typedef struct { const u8* data; u16 frames; u16 loopTo; u8 patch[3]; } SongDef;   // musica FM: 10 bytes por fotograma; patch = parche FM de cada canal\n"
            "typedef struct { const u8* data; u16 frames; u8 ch; } FxDef;\n"
            f"#define NUM_FX {len(fx)}\nextern const SongDef song_menu, song_ingame;\nextern const FxDef fxs[NUM_FX];\nextern const u8 fxPatch[NUM_FX];   // parche FM de cada efecto\n#endif\n")
    c.write('// Generado por tools/export_md_sound.py\n#include "sound_data.h"\n')
    for key, name in (("menu", "ER-Menu.bin"), ("ingame", "ER-ingame.bin")):
        d, n, ls = music(name)
        print(name, n, "fotogramas (", n / 50, "s ), bucle en", ls, "bytes", len(d))
        c.write(carr("song_" + key + "_data", d))
        c.write(f"const SongDef song_{key} = {{ song_{key}_data, {n}, {ls}, {{{SONG_PATCH[key]}}} }};\n")
    for i, (ch, n, d) in enumerate(fx):
        c.write(carr(f"fx{i}_data", d))
    c.write("const u8 fxPatch[NUM_FX] = {" + ",".join(map(str, patch)) + "};\n")
    c.write("const FxDef fxs[NUM_FX] = {" + ",".join(f"{{fx{i}_data,{n},{ch}}}" for i, (ch, n, d) in enumerate(fx)) + "};\n")
    print("efectos:", [(i, n, ch) for i, (ch, n, d) in enumerate(fx)])
    h.close(); c.close()

if __name__ == "__main__":
    main()
