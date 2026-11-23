# Timbres FM (YM2612) - originales y afinados

Afinados de oido en consola con el taller de timbres (`-DTEST_TITLE -DTEST_PATCH`) el 2026-11-23. Todos usan el algoritmo 4: OP1 modula a OP2 y OP3 a OP4 (OP2 y OP4 son las portadoras). Formato por operador: MUL, DT, TL, AR, D1R, D2R, SL, RR. Los valores originales siguen tambien en el historial de git (commit `3537f20`, `ports/md/src/sound.c`).

Las variantes del taller se calculan a partir del original: 1 = suave (FB-2, moduladores +8 de TL, OP4 +10), 2 = redondo (FB/2, +16 en moduladores y OP4), 3 = coro (FB-1, moduladores +4, OP4 = MUL de OP2 con DT 3).

| Parche | Uso | Original | Elegido |
|---|---|---|---|
| 0 | lead de efectos y chasquidos de la intro | FB 3; OP1 1/0/34; OP2 1/0/0; OP3 2/0/40; OP4 2/0/10 (AR 31, resto 0, RR 15) | **variante 1**: FB 1; OP1 TL 42; OP3 TL 48; OP4 TL 20 |
| 1 | grave metalico (explosiones, aterrizaje, puerta) | FB 7; OP1 1/0/18; OP2 1/0/0; OP3 3/0/22; OP4 1/0/6 | **variante 2**: FB 3; OP1 TL 34; OP3 TL 38; OP4 TL 22 |
| 2 | campana (coger/usar objeto) | FB 0; OP1 7/0/38; OP2 1/0/0; OP3 5/0/44; OP4 2/0/8 | **variante 3**: OP1 TL 42; OP3 TL 48; OP4 MUL 1, DT 3, TL 8 |
| 3 | bajo de la musica del menu y de la intro | FB 5; OP1 1/0/26 (D1R 10, SL 5, RR 8); OP3 1/0/30 (D1R 8, SL 5, RR 8); OP4 1/0/8 | **variante 1**: FB 3; OP1 TL 34; OP3 TL 38; OP4 TL 18 |
| 4 | lead de la musica | sin cambios | sin cambios |
| 5 | pad / arpegio de la musica | sin cambios | sin cambios |
| 6 (nuevo) | bajo de la musica del juego | (era el 3) | **variante 3** del 3: FB 4; OP1 TL 30; OP3 TL 34; OP4 MUL 1, DT 3, TL 8 |

La musica del juego usa los parches {5, 6, 4}; el menu {4, 3, 5}; la intro {0, 3, 4} (`SONG_PATCH` en `tools/export_md_sound.py`).
