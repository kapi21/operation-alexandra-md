"""Port a Python del reproductor Arkos Tracker 1 (formato AT10) de Operation Alexandra (H ArkosTrackerPlayer_CPC_MSX.asm).
Reproduce, fotograma a fotograma (50 Hz), los registros del AY-3-8912 que escribiria el original, para convertirlos
a la PSG (SN76489) de la Mega Drive.  Uso: py -3.11 tools/arkos.py  (imprime un resumen de los efectos y las canciones)
"""
import os, sys

FREQ = [
    3822,3608,3405,3214,3034,2863,2703,2551,2408,2273,2145,2025, 1911,1804,1703,1607,1517,1432,1351,1276,1204,1136,1073,1012,
    956,902,851,804,758,716,676,638,602,568,536,506, 478,451,426,402,379,358,338,319,301,284,268,253,
    239,225,213,201,190,179,169,159,150,142,134,127, 119,113,106,100,95,89,84,80,75,71,67,63,
    60,56,53,50,47,45,42,40,38,36,34,32, 30,28,27,25,24,22,21,20,19,18,17,16,
    15,14,13,13,12,11,11,10,9,9,8,8, 7,7,7,6,6,6,5,5,5,4,4,4, 4,4,3,3,3,3,3,2,2,2,2,2, 2,2,2,2,1,1,1,1,1,1,1,1]

def s16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v

class Song:
    def __init__(self, data, base=None):
        self.d = data
        self.base = base if base is not None else self.find_base()
    def b(self, a): return self.d[a - self.base]
    def w(self, a): return self.d[a - self.base] | (self.d[a - self.base + 1] << 8)
    def find_base(self):
        d = self.d
        size = d[10] | (d[11] << 8)
        p0 = d[12] | (d[13] << 8)
        best = None
        for n in range(1, 64):       # n = numero de instrumentos: la tabla ocupa 2n bytes y los datos empiezan justo despues
            base = p0 - 12 - 2 * n
            ptrs = [d[12 + 2 * i] | (d[13 + 2 * i] << 8) for i in range(n)]
            if any(not (base + 12 + 2 * n <= p < base + 12 + size) for p in ptrs): continue
            if ptrs != sorted(ptrs): continue
            best = base                # nos quedamos con el mayor n valido
        if best is None: raise ValueError("no se encuentra la direccion base")
        return best

class Track:
    def __init__(self):
        self.wait = 1; self.pt = 0; self.vol = 0; self.note = 0; self.pitch = 0; self.padd = 0
        self.instr = 0; self.ispeed = 6; self.icpt = 1; self.savept = 0; self.transp = 0

class Player:
    def __init__(self, song, fx=None):
        self.s = song; self.music = song; self.fx = fx or song
        self.ay = [0] * 14                       # registros 0..13 del AY (la 11/12 = periodo de la envolvente)
        self.vol = [0, 0, 0]
        self.retrig = 255
        self.reg13 = 0xFF
        self.sfx = [dict(instr=0, speed=6, cpt=1, pitch=0, vol=0, note=0) for _ in range(3)]
        self.sfx_table = None
    # ---------------- musica ----------------
    def init_music(self):
        s = self.s; d = s.d
        self.speed = d[9]
        size = d[10] | (d[11] << 8)
        self.itable = s.base + 12
        a = s.base + 12 + size
        self.height = s.b(a); self.tr = [Track(), Track(), Track()]
        for i in range(3): self.tr[i].transp = s.b(a + 1 + i)
        self.special_save = s.w(a + 4)
        self.linker = a + 6
        self.speedcpt = 1; self.heightcpt = 1; self.reg13 = 0xFF
        i0 = s.w(self.itable) + 2
        for t in self.tr: t.instr = i0
        self.sp_wait = 1; self.sp_pt = 0; self.digidrum = 0
        self.song_loops = 0
    def init_sfx(self):
        self.sfx_table = self.fx.base + 12
        self.sfx_stop_all()
    def sfx_stop_all(self):
        for t in self.sfx: t['instr'] = 0
    def sfx_play(self, ch, num, vol, note, speed=0, pitch=0):
        h = self.fx.w(self.sfx_table + 2 * num)
        t = self.sfx[ch]
        t['pitch'] = s16(pitch); t['note'] = note; t['vol'] = 15 - vol
        spd = speed or self.fx.b(h)
        t['speed'] = spd; t['cpt'] = spd
        t['instr'] = h + 2
    # ---------------- lectura de pistas ----------------
    def read_track(self, hl):
        s = self.s
        a = s.b(hl); hl += 1
        carry = a & 1; a >>= 1
        if carry:                                   # full optimisation: solo nota
            d = 0x40; a -= 1
            if a >= 0: return hl, False, a, d, 0, 0, 0
            e = s.b(hl); hl += 1
            return hl, False, e, d, 0, 0, 0
        a -= 32
        if a < 0: return hl, True, a + 32, 0, 0, 0, 0
        if a == 0:
            e = s.b(hl); hl += 1
        else:
            e = a - 1
        par = s.b(hl); hl += 1
        d = par; pitch = 0
        if par & 0x80:
            pitch = s.b(hl) | (s.b(hl + 1) << 8); hl += 2
        b = 0
        if par & 0x20:
            b = s.b(hl); hl += 1
        return hl, False, e, d, b, pitch, 0
    def read_special(self):
        s = self.s
        self.sp_wait -= 1
        if self.sp_wait != 0: return
        hl = self.sp_pt
        a = s.b(hl); hl += 1
        carry = a & 1; a >>= 1
        if not carry:                               # espera
            self.sp_pt = hl; self.sp_wait = a; return
        carry = a & 1; a >>= 1
        if a == 0:
            a = s.b(hl); hl += 1
        if carry: self.digidrum = a
        else: self.speed = a
        self.sp_pt = hl; self.sp_wait = 1
    def read_tracks(self):
        s = self.s
        for t in self.tr:
            t.wait -= 1
            if t.wait != 0: continue
            hl, wait, e, d, b, pitch, _ = self.read_track(t.pt)
            t.pt = hl
            if wait:
                t.wait = e; continue
            if d & 1: t.vol = (d >> 1) & 15
            if d & 0x80: t.padd = pitch
            if d & 0x40:
                t.note = (e + t.transp) & 0xFF; t.pitch = 0
                if d & 0x20:                         # instrumento nuevo
                    h = s.w(self.itable + 2 * b)
                    t.ispeed = s.b(h); t.icpt = t.ispeed
                    r = s.b(h + 1)
                    if r: self.retrig = r
                    h += 2
                    t.savept = h; t.instr = h
                else:
                    t.icpt = t.ispeed; t.instr = t.savept
            t.wait = 1
    def linker_step(self):
        s = self.s
        hl = self.linker
        a = s.b(hl); hl += 1
        carry = a & 1; a >>= 1
        if carry:
            self.song_loops += 1
            hl = s.w(hl); a = s.b(hl); hl += 1; a >>= 1
        for i in range(3):
            carry = a & 1; a >>= 1
            if carry: self.tr[i].transp = s.b(hl); hl += 1
        for i in range(3):
            self.tr[i].pt = s.w(hl); hl += 2
        carry = a & 1; a >>= 1
        if carry: self.height = s.b(hl); hl += 1
        carry = a & 1; a >>= 1
        if carry: self.special_save = s.w(hl); hl += 2
        self.linker = hl
        self.sp_pt = self.special_save
        self.sp_wait = 1
        for t in self.tr: t.wait = 1
    # ---------------- generacion de sonido de un instrumento ----------------
    def calc_freq(self, hl, e, tp, b):
        """CalculateFrequency: b = byte desplazado (bit 4 pitch, bit 3 arpegio). Devuelve (hl, freq)."""
        s = self.s
        if b & 0x10:
            tp = (tp + (s.b(hl) | (s.b(hl + 1) << 8))) & 0xFFFF; hl += 2
        a = e
        if b & 0x08:
            a = a + s.b(hl); hl += 1
            if a >= 144: a = 143
        return hl, (FREQ[a] + tp) & 0xFFFF
    def test_manual(self, hl, e, tp, b, manual):
        s = self.s
        if manual:
            f = (s.b(hl) | (s.b(hl + 1) << 8)); hl += 2
            return hl, (f + tp) & 0xFFFF
        return self.calc_freq(hl, e, tp, b)
    def play_sound(self, hl, ch, e, d, tp, is_sfx):
        """Devuelve (hl, ixl); hl==0 si el efecto ha terminado. Escribe self.ay / self.vol."""
        s = self.s; R = self.ay
        b0 = s.b(hl); hl += 1
        if not (b0 & 1):                            # ---- sonido software ----
            b = b0 >> 1
            if not (b & 1):                          # sin segundo byte
                b >>= 1
                a = b & 15
                if a == 0:
                    self.vol[ch] = 0; return hl, 0b1001
                a = max(a - d, 0); self.vol[ch] = a
                b >>= 1
                hl, f = self.calc_freq(hl, e, tp, b)
                R[ch * 2] = f & 255; R[ch * 2 + 1] = (f >> 8) & 255
                return hl, 0b1000
            c = s.b(hl); hl += 1
            ixl = 0b1000
            if c & 31:
                R[6] = c & 31; ixl = 0
            b >>= 1                                  # b = b0 >> 2
            a = max((b & 15) - d, 0); self.vol[ch] = a
            if not (c & 0x20): return hl, ixl | 1
            b >>= 1                                  # b0 >> 3
            hl, f = self.test_manual(hl, e, tp, b, bool(c & 0x40))
            R[ch * 2] = f & 255; R[ch * 2 + 1] = (f >> 8) & 255
            return hl, ixl
        # ---- sonido hardware ----
        b = b0 >> 1
        if b & 1:                                    # retrig
            if self.tr[0].icpt == self.tr[0].ispeed: self.retrig = 0xFE
        b >>= 1                                      # b0 >> 2
        if b & 2:
            if b & 1:                                # fin del sonido
                if is_sfx: return 0, 0
                hl = s.w(hl)
                return self.play_sound(hl, ch, e, d, tp, is_sfx)
            # independiente
            self.vol[ch] = 16
            if b & 0x20:
                ixl = 0b1000
                hl, f = self.test_manual(hl, e, tp, b, bool(b & 4))
                R[ch * 2] = f & 255; R[ch * 2 + 1] = (f >> 8) & 255
            else:
                ixl = 0b1001
            b2 = s.b(hl); hl += 1
            self.reg13 = b2 & 15
            b2 >>= 2
            hl, f = self.test_manual(hl, e, tp, b2, bool(b2 & 4))
            R[11] = f & 255; R[12] = (f >> 8) & 255
            if b2 & 0x20:
                R[6] = s.b(hl); hl += 1; ixl &= ~8
            return hl, ixl
        self.vol[ch] = 16
        ixl = 0b1000
        c = s.b(hl); hl += 1
        self.reg13 = c & 15
        n = 7 - ((c >> 4) & 7)
        if b & 1:                                    # software dependiente
            hl, f = self.test_manual(hl, e, tp, b, bool(b & 4))
            R[ch * 2] = f & 255; R[ch * 2 + 1] = (f >> 8) & 255
            h = f
            carry = 0
            for _ in range(n):
                carry = h & 1; h >>= 1
            if n and carry: h += 1
            if b & 0x20:
                h = (h + (s.b(hl) | (s.b(hl + 1) << 8))) & 0xFFFF; hl += 2
            R[11] = h & 255; R[12] = (h >> 8) & 255
        else:                                        # hardware dependiente
            hl, f = self.test_manual(hl, e, tp, b, bool(b & 4))
            R[11] = f & 255; R[12] = (f >> 8) & 255
            h = (f << n) & 0xFFFF
            if b & 0x20:
                h = (h + (s.b(hl) | (s.b(hl + 1) << 8))) & 0xFFFF; hl += 2
            R[ch * 2] = h & 255; R[ch * 2 + 1] = (h >> 8) & 255
        if c & 0x80:
            R[6] = s.b(hl); hl += 1; ixl = 0
        return hl, ixl
    # ---------------- un fotograma ----------------
    def frame(self):
        """Ejecuta PLY_Play. Devuelve los 14 registros del AY (reg 13 = None si no se reescribe)."""
        self.digidrum = 0
        if not hasattr(self, 'speedcpt'): self.speedcpt = 10 ** 9      # sin musica: solo efectos
        self.speedcpt -= 1
        if self.speedcpt == 0:
            self.heightcpt -= 1
            if self.heightcpt == 0:
                self.linker_step(); self.heightcpt = self.height
            else: pass
            self.read_special()
            self.read_tracks()
            self.speedcpt = self.speed
        ixl = [0, 0, 0]
        if not hasattr(self, 'tr'): self.tr = [Track(), Track(), Track()]; [setattr(t, 'instr', 0) for t in self.tr]
        for ch in (2, 1, 0):
            t = self.tr[ch]
            t.pitch = (t.pitch + t.padd) & 0xFFFF
            tp = s16(t.pitch) >> 2
            if t.instr: hl, ixl[ch] = self.play_sound(t.instr, ch, t.note, t.vol, tp & 0xFFFF, False)
            else: hl, ixl[ch] = 0, 0b1001; self.vol[ch] = 0
            t.icpt -= 1
            if t.icpt == 0:
                t.instr = hl; t.icpt = t.ispeed
            sf = self.sfx[ch]
            if sf['instr']:
                self.s = self.fx
                hl, ixl[ch] = self.play_sound(sf['instr'], ch, sf['note'], sf['vol'], sf['pitch'] & 0xFFFF, True)
                self.s = self.music
                if hl == 0:
                    sf['instr'] = 0; sf['cpt'] = sf['speed']
                else:
                    sf['cpt'] -= 1
                    if sf['cpt'] == 0:
                        sf['instr'] = hl; sf['cpt'] = sf['speed']
        R = self.ay
        R[7] = ixl[0] | (ixl[1] << 1) | (ixl[2] << 2)
        R[7] = (ixl[0] & 9) | ((ixl[1] & 9) << 1) | ((ixl[2] & 9) << 2)
        R[8], R[9], R[10] = self.vol
        r13 = self.reg13
        write13 = (r13 != self.retrig)
        if write13: self.retrig = r13
        return list(R[:13]) + [r13 if write13 else None]

def load(path):
    return Song(open(path, "rb").read())

if __name__ == "__main__":
    base = "operation-alexandra/project/musica/"
    for name in ("ER-FX.bin", "ER-Menu.bin", "ER-ingame.bin"):
        sg = load(base + name)
        print(name, "base", hex(sg.base), "len", len(sg.d), "speed", sg.d[9])
