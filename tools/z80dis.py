"""Desensamblador lineal Z80 minimo (usa el del paquete z80). Uso: python tools/z80dis.py fichero.bin base inicio [n_instr]
base/inicio en hex (p.ej. 0965 0965)."""
import sys
from z80 import Z80Machine


def disasm(data, base, start, n=80):
    out, a = [], start
    for _ in range(n):
        o = a - base
        if o < 0 or o >= len(data): break
        chunk = bytes(data[o:o + 4]) + b'\0' * 4
        text, size = Z80Machine._disasm(chunk)
        out.append((a, data[o:o + size].hex(), text))
        a += size
    return out


if __name__ == '__main__':
    d = open(sys.argv[1], 'rb').read()
    base, start = int(sys.argv[2], 16), int(sys.argv[3], 16)
    n = int(sys.argv[4]) if len(sys.argv) > 4 else 80
    for a, h, t in disasm(d, base, start, n):
        print(f'{a:04X}  {h:10s} {t}')
