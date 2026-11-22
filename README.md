# Operation Alexandra — ports / escena retro

Proyecto alrededor del juego **Operation Alexandra** (Amstrad **CPC 64 KB** Mode 0, GPL v3): documentación del original, experimento de port a **Sega Master System**, e ideas de remake (destino consola preferido: **Mega Drive**).

## Empezar aquí

1. **[HANDOFF.md](HANDOFF.md)** — estado de sesión y próximo paso
2. **[docs/ideas-escena-retro.md](docs/ideas-escena-retro.md)** — dirección (MD preferido; MSX2 = max reuso ASM)
3. **[docs/continuar.md](docs/continuar.md)** — prototipo SMS
4. **[docs/handoff.md](docs/handoff.md)** — detalle técnico SMS
5. **[CONTINUAR.txt](CONTINUAR.txt)** — recordatorio de una línea

## Estado

| Área | Estado |
|------|--------|
| Fuente CPC | `operation-alexandra/` (intacta; CPC 64 KB, sprites software) |
| Remake Mega Drive | `ports/md/` — **jugable en hardware real**: 49 pantallas, combate, HUD, 1 efecto de sonido (`ports\md\deploy.bat`) |
| Prototipo SMS | Pantalla 18 + héroe + scroll — **pausado** el rewrite completo en C |
| Dirección | Remake fiel; consola preferida **Mega Drive**; alt. **MSX2** ([ideas](docs/ideas-escena-retro.md)) |

### Compilar el prototipo SMS

```powershell
cd "c:\@MIS PROYECTOS\OPA_SMS"
.\build_test.bat
```

ROM: `bin\test.sms`

## Estructura del repo

```
OPA_SMS/
├── operation-alexandra/   # Juego original (ASM, assets, música)
├── src/                   # Prototipo SMS (fuentes activas)
├── tools/                 # Scripts de conversión CPC→SMS
├── bin/  build/           # ROM e intermedios
├── lib/devkitsms/         # DevKitSMS
├── Emulicious/            # Emulador local
├── ports/sms/             # Notas + artifacts del experimento SMS
├── docs/                  # Handoff, ideas, arquitectura
└── archive/               # Zips, scratch, experimentos viejos
```

## Créditos del juego original

- Code & Engine: Javier García Navarro (@_jgnavarro)
- Gfx & Game Design: Rafa Castillo (@Azicuetano)
- Music & Fx: John McKlain (@elmcklain)

Licencia: **GPL v3**.
