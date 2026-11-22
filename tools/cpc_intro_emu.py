"""Ejecuta la intro del original (DISC.BIN del disco, desde #118B) en un Z80 emulado y graba lo que pasa en pantalla.
Por cada fotograma (50 Hz) guarda la VRAM (#C000), las 16 tintas, el modo y los registros del CRTC, y anota los cambios.
Uso (raiz): python tools/cpc_intro_emu.py <carpeta con DISC.BIN, LOADERSP.SCR, INIRUSO.BIN, RUSO.EXO> <salida.npz> [segundos] [fotogramas con tecla pulsada, separados por comas]
"""
import sys, os
import numpy as np
from z80 import Z80Machine

TICKS_LINE = 256            # 64 us a 4 MHz
INT_LINES = 52              # el gate array interrumpe cada 52 lineas
FRAME_INTS = 6              # 312 lineas = 6 interrupciones


def run(files, secs=240, keyframes=()):
    """files: {nombre: bytes} del disco. Devuelve un dict de arrays (ver savez de abajo)."""
    keyframes = set(keyframes)
    m = Z80Machine()
    def load(name, addr): m.set_memory_block(addr, files[name])
    load('DISC.BIN', 0x0965); load('LOADERSP.SCR', 0xC000); load('INIRUSO.BIN', 0xBA79); load('RUSO.EXO', 0x4931)
    m.pc = 0x118B; m.sp = 0xC000; m.iff1 = m.iff2 = 0
    st = {'pen': 0, 'ink': [0x54] * 17, 'mode': 0, 'crtc_sel': 0, 'crtc': [0] * 18, 'psg_sel': 0, 'ppi_c': 0, 'kbrow': 0, 'frame': 0, 'ppi_a': 0, 'ay': [0] * 14, 'psg_mode': 0}
    st['crtc'][1] = 40; st['crtc'][2] = 46; st['crtc'][6] = 25; st['crtc'][7] = 30; st['crtc'][12] = 0x30
    def outp(port, value):
        hi = port >> 8
        if (hi & 0xC0) == 0x40:                       # gate array (#7Fxx)
            f = value >> 6
            if f == 0: st['pen'] = 16 if value & 0x10 else value & 15
            elif f == 1: st['ink'][st['pen']] = 0x40 | (value & 31)
            elif f == 2: st['mode'] = value & 3
        elif (hi & 0x43) == 0x00: st['crtc_sel'] = value & 31     # #BCxx
        elif (hi & 0x43) == 0x01:                                   # #BDxx
            if st['crtc_sel'] < 18: st['crtc'][st['crtc_sel']] = value
        elif (hi & 0x0B) == 0x00:                                                 # #F4xx: bus de datos del PSG
            st['ppi_a'] = value
            if st['psg_mode'] == 3: st['psg_sel'] = value & 15                    # en modo 'seleccionar' el PSG sigue al bus
            elif st['psg_mode'] == 2 and st['psg_sel'] < 14: st['ay'][st['psg_sel']] = value
        elif (hi & 0x0B) == 0x02:                                                 # #F6xx: control del PSG (bits 7-6) y fila del teclado
            st['ppi_c'] = value; st['kbrow'] = value & 15
            st['psg_mode'] = value >> 6
            if st['psg_mode'] == 3: st['psg_sel'] = st['ppi_a'] & 15
            elif st['psg_mode'] == 2 and st['psg_sel'] < 14: st['ay'][st['psg_sel']] = st['ppi_a']
    def inp(port):
        hi = port >> 8
        if (hi & 0x0B) == 0x00:                       # #F4xx: PSG reg 14 = matriz del teclado
            if st['frame'] in keyframes and st['kbrow'] == 5: return 0xFF & ~0x80   # espacio (fila 5, bit 7)
            return 0xFF
        if (hi & 0x0B) == 0x01: return 0x1E | (1 if st['vsync'] else 0)        # #F5xx: bit 0 = VSYNC
        return 0xFF
    st['vsync'] = False
    m.set_output_callback(outp); m.set_input_callback(inp)
    # puntos de control de la intro: #16B8 empieza a escribir un texto, #166F espera con tecla (triangulo), #1774 fundido de salida
    BPS = {0x16B8: 'escribe', 0x166F: 'espera', 0x1774: 'fundido'}
    for a in BPS: m.set_breakpoint(a)
    marks = []
    frames, inks, modes, crtcs, pcs, zones, ays = [], [], [], [], [], [], []
    nfr = int(secs * 50)
    # lineas relativas al inicio del VSYNC (linea 240 de la pantalla): VSYNC 0..7, interrupciones en 2,54,...,262 (2 lineas tras el VSYNC y cada 52);
    # la zona visible va de la relativa 72 a la 271. Se fotografian las tintas en mitad de cada franja entre interrupciones visibles.
    EV = sorted([(0, 'vs1'), (8, 'vs0')] + [(2 + 52 * k, 'int') for k in range(6)] + [(r, 'snap') for r in (88, 132, 184, 236, 267)])
    for fr in range(nfr):
        st['frame'] = fr; line = 0; zs = []
        for (l, ev) in EV + [(312, 'end')]:
            if l > line:
                m.ticks_to_stop = TICKS_LINE * (l - line)
                while True:
                    rv = m.run()
                    if rv & m._BREAKPOINT_HIT:
                        marks.append((fr, BPS.get(m.pc, hex(m.pc)))); m.step_over_breakpoint()
                        if m.ticks_to_stop > 0: continue
                    break
                line = l
            if ev == 'vs1': st['vsync'] = True
            elif ev == 'vs0': st['vsync'] = False
            elif ev == 'int':
                if m.iff1: m.on_handle_active_int()
            elif ev == 'snap': zs.append(list(st['ink']))
        mem = bytes(m.memory[0xC000:0x10000])
        frames.append(np.frombuffer(mem, np.uint8)); inks.append(list(st['ink'])); modes.append(st['mode']); crtcs.append(list(st['crtc'])); pcs.append(m.pc); zones.append(zs); ays.append(list(st['ay']))
        if 0xBA79 <= m.pc < 0xBD00 and fr > 0:
            print('salta a INIRUSO (fin de la intro) en el fotograma', fr); break
    # zones[f][z][pen]: z = lineas 0-33, 34-85, 86-137, 138-189, 190-199; ay[f] = registros 0-13 del AY al final del fotograma
    return dict(vram=np.array(frames), ink=np.array(inks, np.uint8), mode=np.array(modes, np.uint8), crtc=np.array(crtcs, np.uint8),
                pc=np.array(pcs), marks=marks, zones=np.array(zones, np.uint8), ay=np.array(ays, np.uint8))


def main():
    src, out = sys.argv[1], sys.argv[2]
    secs = float(sys.argv[3]) if len(sys.argv) > 3 else 240
    keys = [int(x) for x in sys.argv[4].split(',')] if len(sys.argv) > 4 and sys.argv[4] else []
    files = {n: open(os.path.join(src, n), 'rb').read() for n in ('DISC.BIN', 'LOADERSP.SCR', 'INIRUSO.BIN', 'RUSO.EXO')}
    r = run(files, secs, keys)
    np.savez_compressed(out, **r)
    print('fotogramas:', len(r['vram']))


if __name__ == '__main__':
    main()
