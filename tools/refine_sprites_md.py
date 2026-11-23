"""MODO MD: version de cada sprite con el contorno suavizado a la resolucion de la Mega Drive.
Uso (raiz): python tools/refine_sprites_md.py   (despues de build_sprites_md.py)
Lee las hojas de ports/md/res/*.png (pixeles CPC de modo 0 = 2 px de ancho), y en el borde de la silueta (pixeles que tocan el
transparente) cambia la mitad de un pixel doble cuando forma un escalon: rincones con la vecina de arriba o abajo y la del lado iguales
(reglas de EPX/Scale2x limitadas a la mitad izquierda o derecha). El interior y los colores no cambian; un pixel suelto no se toca.
Escribe ports/md/res/<nombre>_md.png y el bloque de SPRITE ..._md entre marcas en ports/md/res/resources.res.
"""
import re
import numpy as np
from PIL import Image

RES = "ports/md/res/"
SKIP = {"bala", "snow"}                 # 1 tile: demasiado pequenos para ganar nada
BEGIN, END = "// --- MODO MD: contorno suavizado (tools/refine_sprites_md.py) ---", "// --- fin MODO MD ---"


def refine(cell):
    g = cell[:, ::2]
    p = np.pad(g, 1, constant_values=0)
    P = g; A = p[:-2, 1:-1]; D = p[2:, 1:-1]; C = p[1:-1, :-2]; B = p[1:-1, 2:]
    L = np.where((C == A) & (C != D) & (A != B) & (A != P), A, np.where((C == D) & (C != A) & (D != B) & (D != P), D, P))
    R = np.where((A == B) & (A != C) & (B != D) & (A != P), B, np.where((B == D) & (B != A) & (D != C) & (D != P), D, P))
    edge = (P == 0) | (A == 0) | (D == 0) | (B == 0) | (C == 0)      # solo el contorno de la silueta
    L = np.where(edge & ((L == 0) | (P == 0)), L, P)
    R = np.where(edge & ((R == 0) | (P == 0)), R, P)
    both = (L != P) & (R != P)                                        # cambiaria el pixel entero: se deja como estaba
    L = np.where(both, P, L); R = np.where(both, P, R)
    out = np.empty_like(cell); out[:, 0::2] = L; out[:, 1::2] = R
    return out


def main():
    res = open(RES + "resources.res").read()
    res = re.sub(r"\n?" + re.escape(BEGIN) + r".*?" + re.escape(END) + r"\n?", "\n", res, flags=re.S).rstrip("\n") + "\n"
    lines = [BEGIN]
    for name, png, tw, th, rest in re.findall(r'^SPRITE\s+(\w+)\s+"([^"]+)"\s+(\d+)\s+(\d+)\s+(.*)$', res, re.M):
        if name in SKIP or name.endswith("_md"):
            continue
        im = Image.open(RES + png); a = np.array(im); fw, fh = int(tw) * 8, int(th) * 8
        o = a.copy()
        for y in range(0, a.shape[0], fh):
            for x in range(0, a.shape[1], fw):
                o[y:y + fh, x:x + fw] = refine(a[y:y + fh, x:x + fw])
        r = Image.fromarray(o, "P"); r.putpalette(im.getpalette()); r.save(RES + f"{name}_md.png")
        print(f"{name}_md: {int((o != a).sum())} pixeles cambiados")
        lines.append(f'SPRITE {name}_md "{name}_md.png" {tw} {th} {rest.strip()}')
    lines.append(END)
    open(RES + "resources.res", "w").write(res + "\n".join(lines) + "\n")


if __name__ == "__main__":
    main()
