"""Textos del juego en inglés, español y francés -> ports/md/src/lang_data.c/.h
Las letras que no tiene la fuente del original (Ñ, acentos franceses) se codifican como 96 + su posición en export_md_hud.EXTRA,
igual que en las fuentes del HUD y del título. En español no se usan acentos (decisión del usuario), solo la Ñ.
Un texto con '|' son varias líneas consecutivas (los textos del protagonista: 3 líneas de 34 caracteres como máximo).
La intro no se traduce: su texto va grabado como imagen.
Uso (raíz): python tools/export_md_texts.py
"""
import os, sys
sys.path.insert(0, os.path.dirname(__file__))
from export_md_hud import EXTRA

LANGS = ("EN", "ES", "FR")
# clave: (inglés, español, francés[, ancho máximo de cada línea])
T = {
    # textos del protagonista (H Data.asm TEXTO_1..7), 3 líneas en el HUD
    "TEXTO1": ("IT LOOKS LIKE AN OLD ABANDONED|NAZI BASE, AND WHATEVER HAPPENS|HERE DOES NOT SEEM NICE.",
               "PARECE UNA VIEJA BASE NAZI|ABANDONADA, Y LO QUE SEA QUE PASE|AQUI NO PINTA NADA BIEN.",
               "ON DIRAIT UNE VIEILLE BASE NAZIE|ABANDONNÉE, ET CE QUI SE PASSE|ICI N'A PAS L'AIR AGRÉABLE.", 34),
    "TEXTO2": ("THIS SECURITY DOOR WORKS BY|ELECTRONIC OPENING, BUT IT SEEMS|THE BASE IS RUNNING OUT OF POWER.",
               "ESTA PUERTA DE SEGURIDAD TIENE|APERTURA ELECTRONICA, PERO LA|BASE SE ESTA QUEDANDO SIN ENERGIA.",
               "CETTE PORTE DE SÉCURITÉ S'OUVRE|ÉLECTRONIQUEMENT, MAIS LA BASE|SEMBLE MANQUER D'ÉNERGIE.", 34),
    "TEXTO3": ("THIS ENGINE HAS A BROKEN VALVE.|MAYBE IN THE COMMUNICATIONS ROOM|I CAN FIND A SPARE.",
               "ESTE MOTOR TIENE UNA VALVULA ROTA.|QUIZA EN LA SALA DE COMUNICACIONES|ENCUENTRE UNA DE REPUESTO.",
               "CE MOTEUR A UNE VANNE CASSÉE.|DANS LA SALLE DES COMMUNICATIONS|JE TROUVERAI PEUT-ÊTRE UNE PIÈCE.", 34),
    "TEXTO4": ("I'M NOT SURE HOW TO OPEN THIS|DOOR. MAYBE IF I COULD DESTROY|THE OPENING ENGINE.",
               "NO SE MUY BIEN COMO ABRIR ESTA|PUERTA. QUIZA SI PUDIERA DESTRUIR|EL MOTOR QUE LA ABRE.",
               "JE NE SAIS PAS COMMENT OUVRIR|CETTE PORTE. PEUT-ÊTRE EN|DÉTRUISANT LE MOTEUR D'OUVERTURE.", 34),
    "TEXTO5": ("HOLY GOD! I THINK I'VE REACHED THE|COMMAND CENTER OF THESE CREATURES.|I FEEL THE GELID LOOK OF HIS EYE.",
               "DIOS SANTO! CREO QUE HE LLEGADO AL|CENTRO DE MANDO DE ESTOS SERES.|SIENTO LA MIRADA GELIDA DE SU OJO.",
               "MON DIEU! JE CROIS ÊTRE ARRIVÉ AU|CENTRE DE COMMANDE DES CRÉATURES.|JE SENS SON OEIL GLACIAL SUR MOI.", 34),
    "TEXTO6": ("I CAN NOT LET THESE HORRORS GET|OUT OF HERE. I HAVE TO PUT AN END|TO ALL THIS HERE AND NOW.",
               "NO PUEDO DEJAR QUE ESTOS HORRORES|SALGAN DE AQUI. TENGO QUE ACABAR|CON TODO ESTO AQUI Y AHORA.",
               "JE NE PEUX LAISSER CES HORREURS|SORTIR D'ICI. JE DOIS EN FINIR|AVEC TOUT CELA, ICI ET MAINTENANT.", 34),
    "TEXTO7": ("THIS IS THE END, BUT I LEAVE THIS|WORLD WITH THE SATISFACTION OF|HAVING SENT ALL THIS TO THE HELL.",
               "ESTE ES EL FINAL, PERO DEJO ESTE|MUNDO CON LA SATISFACCION DE|HABERLO MANDADO TODO AL INFIERNO.",
               "C'EST LA FIN, MAIS JE QUITTE CE|MONDE AVEC LA SATISFACTION|D'AVOIR ENVOYÉ TOUT CELA EN ENFER.", 34),
    # pausa (H Data.asm TEXTO_PAUSA / CONTINUA / SALIR)
    "PAUSE": ("PAUSE", "PAUSA", "PAUSE", 10),
    "CONTINUE": ("CONTINUE", "CONTINUAR", "CONTINUER", 12),
    "EXIT": ("EXIT", "SALIR", "QUITTER", 12),
    "MAPHINT": ("C=MAP", "C=MAPA", "C=PLAN", 6),       # pausa: el boton C abre el mapa (version MD)
    # estadisticas al acabar la partida (version MD)
    "S_TITLE": ("MISSION REPORT", "INFORME DE LA MISION", "RAPPORT DE MISSION", 30),
    "S_TIME": ("TIME", "TIEMPO", "TEMPS", 20),
    "S_KILLS": ("ENEMIES DOWN", "ENEMIGOS ABATIDOS", "ENNEMIS ABATTUS", 20),
    "S_ITEMS": ("ITEMS FOUND", "OBJETOS", "OBJETS TROUVÉS", 20),
    "S_AREAS": ("AREAS EXPLORED", "ZONAS EXPLORADAS", "ZONES EXPLORÉES", 20),
    "S_BEST": ("BEST TIME", "MEJOR TIEMPO", "MEILLEUR TEMPS", 20),
    "S_RECORD": ("NEW RECORD!", "NUEVO RECORD!", "NOUVEAU RECORD!", 30),
    "S_FAILED": ("MISSION FAILED", "MISION FALLIDA", "MISSION ÉCHOUÉE", 30),
    # pantalla final (centrados)
    "END": ("YOU HAVE MANAGED TO PUT AN END|TO A TERRIBLE THREAT|BY GIVING YOUR OWN LIFE|YOU ARE A TRUE HERO!|OPERATION ALEXANDRA ENDS HERE",
            "HAS LOGRADO ACABAR CON UNA|TERRIBLE AMENAZA|DANDO TU PROPIA VIDA|ERES UN VERDADERO HEROE!|AQUI TERMINA OPERATION ALEXANDRA",
            "TU AS RÉUSSI À METTRE FIN|À UNE TERRIBLE MENACE|EN DONNANT TA PROPRE VIE|TU ES UN VRAI HÉROS!|ICI S'ACHÈVE OPERATION ALEXANDRA", 38),
    # titulo
    "BEST": ("BEST SCORE:", "MEJOR PUNTUACION:", "MEILLEUR SCORE:", 20),
    "LAST": ("LAST SCORE:", "ULTIMA PUNTUACION:", "DERNIER SCORE:", 20),
    "M_START": ("START GAME", "EMPEZAR PARTIDA", "COMMENCER", 18),
    "M_OPTIONS": ("OPTIONS", "OPCIONES", "OPTIONS", 18),
    "M_CREDITS": ("CREDITS", "CREDITOS", "CRÉDITS", 18),
    # creditos
    "C_ORIGINAL": ("ORIGINAL GAME", "JUEGO ORIGINAL", "JEU ORIGINAL", 30),
    "C_PROGRAM": ("PROGRAM", "PROGRAMA", "PROGRAMME", 14),
    "C_GFX": ("GFX AND DESIGN", "GRAFICOS Y DISEÑO", "GRAPHISMES", 18),
    "C_SOUND": ("MUSIC AND FX", "MUSICA Y EFECTOS", "MUSIQUE ET SONS", 18),
    "C_TESTING": ("TESTING", "PRUEBAS", "TESTS", 14),
    "C_PLAYER": ("MUSIC PLAYER", "REPRODUCTOR MUSICAL", "LECTEUR MUSICAL", 30),     # solo en el rodillo final
    "C_HOMAGE": ("TOMMY GUN: HOMAGE TO", "TOMMY GUN: HOMENAJE A", "TOMMY GUN: HOMMAGE À", 30),
    "C_MD": ("MEGA DRIVE VERSION", "VERSION MEGA DRIVE", "VERSION MEGA DRIVE", 30),
    "C_THANKS": ("THANKS FOR PLAYING!", "GRACIAS POR JUGAR!", "MERCI D'AVOIR JOUÉ!", 30),
    # presentacion de personajes antes de los creditos finales (el heroe se llama asi en el manual; los enemigos no tienen
    # nombre oficial: son los del codigo del original, H Malos.asm)
    "CAST": ("THE CAST", "LOS PERSONAJES", "LES PERSONNAGES", 30),
    "N_HERO": ("MIHAIL MASHKOV", "MIHAIL MASHKOV", "MIHAIL MASHKOV", 30),
    "N_HERO2": ("RUSSIAN ARMY OFFICER", "OFICIAL DEL EJERCITO RUSO", "OFFICIER DE L'ARMÉE RUSSE", 38),
    "N_SLUG": ("SLUG", "BABOSA", "LIMACE", 30),
    "N_FROG": ("FROG", "RANA", "GRENOUILLE", 30),
    "N_CLAM": ("CLAM", "ALMEJA", "PALOURDE", 30),
    "N_PLANT": ("PLANT", "PLANTA", "PLANTE", 30),
    "N_CANNON": ("CANNON", "DISPARADOR", "CANON", 30),
    "N_TURRET": ("TURRET", "TORRETA", "TOURELLE", 30),
    "N_OCTOPUS": ("OCTOPUS", "PULPO", "PIEUVRE", 30),
    "N_EYE": ("THE EYE", "EL OJO", "L'OEIL", 30),
    # opciones
    "O_TITLE": ("OPTIONS", "OPCIONES", "OPTIONS", 18),
    "O_LANGUAGE": ("LANGUAGE", "IDIOMA", "LANGUE", 13),
    "O_LANGNAME": ("ENGLISH", "ESPAÑOL", "FRANÇAIS", 12),
    "O_MUSIC": ("MUSIC", "MUSICA", "MUSIQUE", 13),
    "O_SFX": ("SOUND FX", "EFECTOS", "EFFETS", 13),
    "O_DIFFICULTY": ("DIFFICULTY", "DIFICULTAD", "DIFFICULTÉ", 13),
    "O_EASY": ("EASY", "FACIL", "FACILE", 12),
    "O_NORMAL": ("NORMAL", "NORMAL", "NORMAL", 12),
    "O_HARD": ("HARD", "DIFICIL", "DIFFICILE", 12),
    "O_BUTTONS": ("FIRE / JUMP", "DISPARO/SALTO", "TIR / SAUT", 13),
    "O_UPJUMP": ("UP TO JUMP", "ARRIBA SALTA", "HAUT = SAUT", 13),
    "O_ON": ("ON", "SI", "OUI", 12),
    "O_OFF": ("OFF", "NO", "NON", 12),
    "O_SOURCE": ("MUSIC SOURCE", "FUENTE MUSICA", "SOURCE AUDIO", 13),     # FM / CD (CD solo con MSU-MD)
    "O_MDMODE":("MD MODE", "MODO MD", "MODE MD", 13),
    "O_SOUNDTEST": ("SOUND TEST", "PRUEBA SONIDO", "TEST SON", 13),
    "O_SONG": ("MUSIC", "MUSICA", "MUSIQUE", 8),
    "O_FX": ("FX", "EFECTO", "SON", 8),
    "O_INTRO": ("WATCH INTRO", "VER LA INTRO", "VOIR L'INTRO", 25),
    "O_CLEAR": ("CLEAR RECORD", "BORRAR RECORD", "EFFACER RECORD", 25),
    "O_BACK": ("BACK", "VOLVER", "RETOUR", 25),
    "O_SURE": ("ARE YOU SURE?", "SEGURO?", "VRAIMENT?", 18),
    "O_YES": ("YES", "SI", "OUI", 6),
    "O_NO": ("NO", "NO", "NON", 6),
    "HEALTH": ("HEALTH", "SALUD", "SANTÉ", 6),          # rotulo de la barra de vida del HUD (6 casillas)
    "DEVMODE": ("DEVELOPER MODE", "MODO DESARROLLADOR", "MODE DÉVELOPPEUR", 20),
}


def encode(s):
    out = ""
    for ch in s:
        if ch in EXTRA: out += chr(96 + EXTRA.index(ch))
        elif 32 <= ord(ch) < 96: out += ch
        else: raise ValueError(f"caracter sin glifo: {ch!r} en {s!r}")
    return out


def cstr(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'


def main():
    ids, cols = [], [[] for _ in LANGS]
    for key, val in T.items():
        texts, width = val[:3], val[3]
        nl = None
        for li, txt in enumerate(texts):
            lines = txt.split('|')
            if nl is None: nl = len(lines)
            if len(lines) != nl: raise ValueError(f"{key} ({LANGS[li]}): {len(lines)} lineas, el ingles tiene {nl}")
            for ln in lines:
                if len(ln) > width: raise ValueError(f"{key} ({LANGS[li]}): '{ln}' tiene {len(ln)} > {width}")
            cols[li] += [encode(ln) for ln in lines]
        ids.append((key, len(cols[0]) - nl, nl))
    n = len(cols[0])
    with open("ports/md/src/lang_data.h", "w", encoding="utf-8") as h:
        h.write("#ifndef LANG_DATA_H\n#define LANG_DATA_H\n#include <genesis.h>\n// Generado por tools/export_md_texts.py\n")
        h.write(f"#define NUM_LANGS {len(LANGS)}\n#define NUM_TEXTS {n}\n")
        h.write("enum { " + ", ".join(f"LANG_{l}" for l in LANGS) + " };\n")
        h.write("enum {\n" + "".join(f"    T_{k} = {i},{'   // ' + str(nl) + ' lineas' if nl > 1 else ''}\n" for k, i, nl in ids) + "};\n")
        h.write("extern const char* const texts[NUM_LANGS][NUM_TEXTS];\n#endif\n")
    with open("ports/md/src/lang_data.c", "w", encoding="utf-8") as c:
        c.write('// Generado por tools/export_md_texts.py (letras extra: codigos 96.., ver export_md_hud.EXTRA)\n#include "lang_data.h"\n')
        c.write("const char* const texts[NUM_LANGS][NUM_TEXTS] = {\n")
        for li, l in enumerate(LANGS):
            c.write("  { // " + l + "\n" + "".join(f"    {cstr(s)},\n" for s in cols[li]) + "  },\n")
        c.write("};\n")
    print(f"{n} textos x {len(LANGS)} idiomas")


if __name__ == "__main__":
    main()
