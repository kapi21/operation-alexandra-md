"""Lista y extrae los ficheros de un .dsk extendido de Amstrad CPC (formato DATA, directorio AMSDOS).
Uso (raiz): python tools/dsk_extract.py operation-alexandra/operation-alexandra.dsk [carpeta_salida]
Sin carpeta de salida solo lista. Los ficheros con cabecera AMSDOS se guardan sin ella e informan carga/ejecucion."""
import sys, os, struct


def read_dsk(path):
    d = open(path, 'rb').read()
    assert d.startswith(b'EXTENDED CPC DSK'), 'solo DSK extendido'
    ntr, nsd = d[0x30], d[0x31]
    sizes = d[0x34:0x34 + ntr * nsd]
    sectors = {}            # (pista, id) -> datos
    off = 0x100
    for t in range(ntr * nsd):
        if sizes[t] == 0: continue
        tr = d[off:off + sizes[t] * 256]
        n = tr[0x15]
        p = 0x100
        for s in range(n):
            info = tr[0x18 + s * 8: 0x20 + s * 8]
            sid, ln = info[2], info[6] | (info[7] << 8)
            if ln == 0: ln = 128 << info[3]
            sectors[(tr[0x10], sid)] = tr[p:p + ln]
            p += ln
        off += sizes[t] * 256
    return sectors


def block(sectors, b):          # formato DATA: sectores C1..C9, bloques de 1 KB (2 sectores)
    out = b''
    for k in range(2):
        ls = b * 2 + k
        out += sectors[(ls // 9, 0xC1 + ls % 9)]
    return out


def files(sectors):
    dr = b''.join(sectors[(0, 0xC1 + i)] for i in range(4))
    ents = {}
    for i in range(64):
        e = dr[i * 32:(i + 1) * 32]
        if e[0] == 0xE5: continue
        name = (e[1:9].decode('latin-1').rstrip() + '.' + bytes(c & 0x7F for c in e[9:12]).decode('latin-1').rstrip())
        ents.setdefault(name, []).append((e[12], e[15], [b for b in e[16:32] if b]))
    for name, ex in ents.items():
        data = b''
        for (_, recs, blks) in sorted(ex):
            raw = b''.join(block(sectors, b) for b in blks)
            data += raw[:recs * 128]
        yield name, data


def amsdos(data):
    if len(data) >= 128 and sum(data[:67]) & 0xFFFF == struct.unpack('<H', data[67:69])[0]:
        ln, load, exe = struct.unpack('<H', data[24:26])[0], struct.unpack('<H', data[21:23])[0], struct.unpack('<H', data[26:28])[0]
        return data[128:128 + ln], load, exe
    return data, None, None


if __name__ == '__main__':
    sec = read_dsk(sys.argv[1])
    out = sys.argv[2] if len(sys.argv) > 2 else None
    if out: os.makedirs(out, exist_ok=True)
    for name, data in files(sec):
        body, load, exe = amsdos(data)
        print(f'{name:14s} {len(body):6d} bytes' + (f'  carga #{load:04X} ejecuta #{exe:04X}' if load is not None else '  (sin cabecera)'))
        if out: open(os.path.join(out, name), 'wb').write(body)
