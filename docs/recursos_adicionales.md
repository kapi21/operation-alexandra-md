# Recursos Adicionales: Operation Alexandra

Documentación de recursos adicionales encontrados en el proyecto original que pueden ser útiles para el port a SMS.

---

## 📚 Documentación Oficial

### Making-of (Proceso de Creación)

Disponible en dos idiomas:
- **Inglés:** `documents/making-of-operation-alexandra(english).pdf`
- **Español:** `documents/making-of-operation-alexandra(spanish).pdf`

Estos documentos contienen información sobre el proceso de desarrollo del juego, decisiones de diseño y detalles técnicos de la implementación original.

### Instrucciones del Juego

Disponible en dos idiomas:
- **Inglés:** `documents/instructions-operation-alexandra(english).pdf`
- **Español:** `documents/instructions-operation-alexandra(spanish).pdf`

Manuales de usuario con controles, objetivos del juego y mecánicas de gameplay.

---

## 🎵 Música Original

### Archivos MP3

El juego incluye 3 pistas musicales en formato MP3:

| Archivo | Descripción | Tamaño |
|---------|-------------|--------|
| `operation-alexandra-music-01-intro.mp3` | Música de introducción | 1.1 MB |
| `operation-alexandra-music-02-menu.mp3` | Música del menú principal | 1.0 MB |
| `operation-alexandra-music-03-ingame.mp3` | Música durante el juego | 3.3 MB |

**Compositor:** John McKlain (@elmcklain)

### Conversión para SMS

Para usar estas músicas en la Sega Master System:

1. **Formato original:** Las músicas están en formato Arkos Tracker (AKS) en el código fuente
2. **Chip de sonido CPC:** AY-3-8912 (3 canales PSG)
3. **Chip de sonido SMS:** SN76489 (4 canales PSG)

**Herramientas recomendadas:**
- **Arkos Tracker 2:** Para editar las músicas originales
- **PSGlib:** Para reproducir música en SMS
- **Vortex Tracker:** Para convertir entre formatos PSG

**Proceso de conversión:**
1. Extraer archivos .aks del código fuente
2. Convertir de AY-3-8912 a SN76489 (ajustar canales)
3. Exportar a formato PSG compatible con PSGlib
4. Integrar con DevKitSMS

---

## 👥 Autores y Créditos

### Equipo Principal

- **Code & Engine:** Javier García Navarro (@_jgnavarro)
- **Gfx & Game Design:** Rafa Castillo (@Azicuetano)
- **Music & Fx:** John McKlain (@elmcklain)

### Código de Terceros

El juego utiliza las siguientes bibliotecas:

#### Exomizer 2 Z80 Decoder
- **Autor original:** Magnus Lind (algoritmo de compresión)
- **Decoder Z80:** Metalbrain
- **Optimizaciones:** Antonio Villena y Urusergi
- **Uso:** Compresión de datos del juego

#### Arkos Tracker Player
- **Autor:** Targhan
- **Uso:** Reproducción de música en formato AKS
- **Archivo:** `H ArkosTrackerPlayer_CPC_MSX.asm` (47,590 líneas)

---

## 📦 Formatos de Distribución

### Archivos Disponibles

| Archivo | Formato | Descripción |
|---------|---------|-------------|
| `operation-alexandra.cpr` | Cartucho CPC Plus | Empaquetado Plus (si existe); el fuente del repo es CPC 64 KB |
| `operation-alexandra.cdt` | Cinta CPC | Versión en cinta (63 KB) |
| `operation-alexandra.dsk` | Disco CPC | Versión en disco (195 KB) |

### Diferencias entre Formatos

- **CPR (Cartucho):** Versión completa con todos los recursos sin comprimir
- **CDT (Cinta):** Versión comprimida con Exomizer
- **DSK (Disco):** Versión intermedia con compresión parcial

---

## 🎮 Gesture to Chicago's 30

El proyecto incluye un subdirectorio `gesture-to-chicagos30/` con:
- `gesture-to-chicagos30.txt`

Este parece ser contenido adicional o un easter egg del juego.

---

## 🛠️ Compilación del Código Original

### Requisitos

- **WinAPE:** Emulador de Amstrad CPC con ensamblador integrado
- **Archivo principal:** `H Ppal.asm`

### Pasos para Compilar

Según el README.txt del proyecto:

1. Abrir WinAPE
2. Presionar F3 (Assembler)
3. File → Open
4. Seleccionar `H Ppal.asm`
5. Presionar F9 (Assemble)
6. Presionar OK

El juego se compilará y ejecutará directamente en el emulador.

---

## 📋 Estructura del Proyecto Original

```
operation-alexandra/
├── authors.txt                      # Información de autores
├── operation-alexandra.cpr          # Empaquetado Plus (opcional; fuente = CPC 64KB)
├── operation-alexandra.cdt          # Cinta CPC
├── operation-alexandra.dsk          # Disco CPC
├── documents/                       # Documentación
│   ├── making-of-operation-alexandra(english).pdf
│   ├── making-of-operation-alexandra(spanish).pdf
│   ├── instructions-operation-alexandra(english).pdf
│   └── instructions-operation-alexandra(spanish).pdf
├── music/                           # Música en MP3
│   ├── operation-alexandra-music-01-intro.mp3
│   ├── operation-alexandra-music-02-menu.mp3
│   └── operation-alexandra-music-03-ingame.mp3
├── gesture-to-chicagos30/           # Contenido adicional
│   └── gesture-to-chicagos30.txt
└── project/                         # Código fuente
    ├── README.txt
    ├── H Ppal.asm                   # Archivo principal
    ├── H Constantes.asm
    ├── H Sprites.asm
    ├── ... (22 archivos .asm)
    └── Alexandre/                   # Sprites binarios
        ├── hero-inf-der.bin
        ├── hero-sup-izq.bin
        └── ... (16 archivos .bin)
```

---

## 🎯 Utilidad para el Port SMS

### Alta Prioridad

1. **PDFs de Making-of:** Información sobre decisiones de diseño y mecánicas del juego
2. **Código fuente:** Ya analizado y documentado
3. **Sprites .bin:** Ya convertidos a formato SMS

### Media Prioridad

1. **Música MP3:** Referencia para conversión a formato PSG
2. **Instrucciones del juego:** Entender mecánicas y objetivos
3. **Archivos .aks:** Para conversión directa de música

### Baja Prioridad

1. **Archivos .cdt/.dsk:** Versiones comprimidas (menos útiles que .cpr)
2. **Gesture to Chicago's 30:** Contenido adicional (opcional)

---

## 📝 Recomendaciones

### Para el Port

1. **Leer los PDFs de Making-of:** Pueden contener información valiosa sobre:
   - Decisiones de diseño de niveles
   - Balanceo de dificultad
   - Mecánicas ocultas o secretos
   - Optimizaciones específicas del CPC

2. **Revisar las instrucciones:** Para entender:
   - Controles exactos
   - Objetivos de cada nivel
   - Sistema de puntuación
   - Power-ups y objetos

3. **Analizar la música:** Para:
   - Identificar temas musicales por nivel
   - Planificar conversión a SN76489
   - Mantener la atmósfera original

### Para la Documentación

Considerar añadir al proyecto SMS:
- Traducción de instrucciones adaptadas a SMS
- Créditos completos del equipo original
- Notas sobre diferencias entre versiones CPC y SMS

---

## 🔗 Enlaces Útiles

### Herramientas de Música

- **Arkos Tracker 2:** https://www.julien-nevo.com/arkostracker/
- **Vortex Tracker:** http://bulba.untergrund.net/vortex_e.htm
- **PSGlib:** https://github.com/sverx/PSGlib

### Documentación

- **AY-3-8912 Datasheet:** Chip de sonido del CPC
- **SN76489 Datasheet:** Chip de sonido de la SMS
- **Arkos Tracker Format:** Especificación del formato .aks

---

## 📊 Resumen

El proyecto original incluye recursos muy completos:

- ✅ **Código fuente completo** (22 archivos .asm)
- ✅ **Sprites binarios** (16 archivos .bin)
- ✅ **Documentación de desarrollo** (Making-of en 2 idiomas)
- ✅ **Instrucciones de juego** (2 idiomas)
- ✅ **Música original** (3 pistas en MP3)
- ✅ **Múltiples formatos** (CPR, CDT, DSK)

Esto hace que el port sea mucho más fiel al original y facilita enormemente el desarrollo.

---

## 🎉 Conclusión

Los recursos adicionales encontrados son extremadamente valiosos para el port. Los PDFs de Making-of pueden contener información técnica y de diseño que no está en el código, y las músicas en MP3 sirven como referencia para la conversión al chip de sonido de la SMS.

**Próximos pasos recomendados:**
1. Leer los PDFs de Making-of para entender mejor el diseño del juego
2. Revisar las instrucciones para documentar todas las mecánicas
3. Planificar la conversión de música para fases posteriores del port
