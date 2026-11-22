# Insights Técnicos del Making-of

Información técnica extraída del documento oficial "Making-of Operation Alexandra" relevante para el port a Sega Master System.

---

## 🎯 Información General del Proyecto

### Equipo y Desarrollo

- **Duración:** Noviembre 2017 - Octubre 2018 (~11 meses)
- **Motor:** "La Hormigonera" (engine en ASM de JGNavarro)
- **Tamaño final:** 64KB exactos (solo 150 bytes libres antes de compresión)
- **Intro:** 17KB obtenidos comprimiendo todo el juego con Exomizer

### Herramientas Utilizadas

| Categoría | Herramienta | Uso |
|-----------|-------------|-----|
| Sprites | Aseprite | Animaciones de protagonista, enemigos, explosiones |
| Tiles | Pro-Motion (Cosmigo) | Diseño de tiles y supertiles (pixel 2:1 anamórfico) |
| Niveles | Tiled | Creación de pantallas basadas en supertiles |
| Música | Arkos Tracker 1.0 | Música y efectos de sonido |
| Conversión | Python (custom) | Conversión TMX→ASM, bitmap→CPC |
| Emulación | WinAPE 2.0b2 | Desarrollo y testing |
| Código | Sublime Text | Editor de código ASM |

---

## 🎮 Sistema de Tiles y Supertiles

### Especificaciones

- **Tileset principal:** 256 tiles de 4×8 píxeles
- **Tileset secundario:** 192 tiles de 4×8 píxeles (font, HUD, menú, objetos, boss)
- **Supertiles:** 230 supertiles de tamaños variables (~4KB de definiciones)
- **Pantallas:** 51 pantallas de 40×20 tiles (800 tiles por pantalla)
- **Tamaño promedio por pantalla:** 126 bytes (¡compresión de 800 tiles en 126 bytes!)

### Sistema de Compresión

El sistema de supertiles permite:
1. **Repetición horizontal:** Supertiles repetidos en la misma línea
2. **Repetición vertical:** Supertiles repetidos en columna
3. **Repetición en pantalla:** Supertiles usados múltiples veces
4. **Overlapping:** Solapamiento de supertiles para crear profundidad

> [!WARNING]
> **Peligro del overlapping excesivo**
> 
> Aunque permite pantallas de solo 32 bytes, puede generar 1,600 tiles a dibujar, haciendo el tiempo de pintado insoportable.

### Workflow de Creación de Niveles

```
1. Diseño en Pro-Motion → Tiles y supertiles
2. Creación en Tiled → Pantallas con supertiles (no tiles individuales)
3. Exportación TMX → Metainformación de la pantalla
4. Conversión Python → screen2CPC.py traduce TMX a ASM
5. Integración → Código ASM listo para el juego
```

**Ventaja para el port:** Este sistema es perfectamente adaptable a SMS usando DevKitSMS.

---

## 👾 Sistema de Sprites e Interrupciones

### Gestión de Sprites por Interrupciones

El juego usa un sistema de interrupciones para pintar sprites sin flicker:

| Interrupción | Área de Pantalla | Step 0 (Frame par) | Step 1 (Frame impar) |
|--------------|------------------|-------------------|---------------------|
| 0 | Área superior | Hero: Guardar fondo | Enemy 1: Restaurar fondo, mover, pintar |
| 1 | HUD | Hero: Pintar sprite | Disparos: Capturar fondo, pintar |
| 2 | Área superior juego | Efectos de paleta, teclado, Arkos Player | - |
| 3 | Área media juego | - | Enemy 5 y 3: Restaurar, mover, pintar |
| 4 | Área inferior juego | - | Enemy 2 y 4: Restaurar, mover, pintar |
| 5 | Área inferior | Hero: Restaurar fondo | Disparos: Restaurar fondo |

### Rendimiento

- **Protagonista:** 12×24 px a 50 FPS
- **Enemigos:** 5 sprites de hasta 16×16 px a 25 FPS
- **Disparos del héroe:** 2 proyectiles de 4×6 px a 50 FPS
- **Disparos enemigos:** 3 proyectiles de 4×6 px a 50 FPS

### Optimizaciones de Memoria

1. **Buffer de fondo enemigos:** 3KB (solo área de movimiento predecible)
2. **Buffer completo:** 13KB (no disponible, demasiado grande)
3. **Sprites rotados:** Solo se almacenan mirando a la derecha, se rotan al vuelo
4. **Protagonista pre-rotado:** Mitad rotado, mitad no (tiempo predecible para interrupciones)

> [!IMPORTANT]
> **Diferencia clave para SMS**
> 
> CPC usa sprites software (captura/restaura fondo). SMS usa sprites hardware (VDP gestiona automáticamente). Esto **simplifica enormemente** el port.

---

## 🤖 Inteligencia Artificial

### Disparo a Coordenadas Específicas

**Problema:** Enemigos disparan al protagonista (algoritmo complejo en 8 bits)

**Solución inicial:** Algoritmo de Bresenham
- ❌ Problema: Píxeles contiguos → 4× más rápido en X que en Y

**Solución final:** Algoritmo "Evaristo" modificado
- ✅ Compensación anamórfica 4:1 horizontal (pixel 2:1 + 2 píxeles/byte)
- ✅ Velocidad constante independiente de la dirección
- ✅ Usa raíces cuadradas y punto flotante (optimizado para Z80)

### Comportamientos de Enemigos

#### Predictibilidad
- **Gesto característico:** Enemigos avisan antes de disparar
- **Cadencia fija:** Algunos enemigos disparan con ritmo predecible
- **Momento de disparo:** Otros eligen cuándo disparar (Almeja, Torreta, Planta)

#### Reacciones al Ataque
- **Cambio de trayectoria:** Algunos enemigos cambian dirección al recibir impacto
- **Frecuencia baja:** No siempre ocurre (elemento sorpresa)

#### Cambios de Dirección
- **Rana:** Rutas prefijadas con cambios basados en acciones del jugador + azar

### Vulnerabilidad

- **Enemigos inmortales:** Algunos no pueden morir
- **Invulnerabilidad temporal:** Algunos se cierran y se vuelven invulnerables
- **Saltos variables:** Algunos saltan entre 3 y 11 veces su altura
- **Disparos parabólicos:** Algunos disparan 2 balas con trayectoria parabólica
- **Mecanismos persistentes:** Al morir, algunos dejan objetos con los que interactuar

---

## 🎨 Efectos Visuales

### 1. Efecto Crepuscular (Twilight)
- **Implementación:** Cambio de paleta después de pintar el HUD
- **Uso:** Pantallas del sótano con generador sin combustible
- **Técnica:** Paleta oscurecida para sensación de penumbra

### 2. Efecto de Nieve (Snow)
- **Implementación:** Tiles con colores específicos + cambios de paleta sucesivos
- **Uso:** Pantallas exteriores con tormenta de nieve
- **Técnica:** 3 velocidades de copos mediante animación de paleta
- **Ventaja:** Cubre gran parte de la pantalla sin afectar rendimiento

### 3. Efecto de Rayo (Beam)
- **Implementación:** Sacrificio de 1 tinta de la paleta
- **Uso:** Área del OVNI con rayos alienígenas
- **Técnica:** Frames pares (naranja) / Frames impares (amarillo) = vibración

### 4. Efecto Flash
- **Implementación:** Cambio a paleta más clara durante 2 frames
- **Uso:** Jefe final al recibir daño
- **Técnica:** Similar al efecto crepuscular

> [!TIP]
> **Aplicabilidad a SMS**
> 
> Todos estos efectos son perfectamente portables a SMS usando `SMS_loadBGPalette()` y `SMS_loadSpritePalette()`.

---

## 🎵 Música y Efectos de Sonido

### Música

| Pista | Duración | Tamaño | Canales | Inspiración |
|-------|----------|--------|---------|-------------|
| Intro | 38s | 425 bytes | 2 (+ 1 para diálogos FX) | Música sintética años 80 |
| Menú | 23s | 717 bytes | 3 | Coros del ejército ruso |
| In-game | 1m 55s | 699 bytes | 3 | John Carpenter (horror/misterio) |

**Total música:** 1,841 bytes

### Efectos de Sonido

**Sistema de reutilización:** 12 efectos base → 19 efectos diferentes

| Orden | Nº | Nombre | Valor | Canal | Nota |
|-------|-----|--------|-------|-------|------|
| 00 | 1 | Disparo héroe | 36 | 1 | C3 |
| 01 | 2 | Salto | 35 | 0 | B2 |
| 02 | 2 | Aterrizaje | 26 | 0 | D2 |
| 03 | 3 | Explosión pequeña | 33 | 1 | A2 |
| 04 | 3 | Explosión grande | 50 | 1 | D4 |
| 05 | 4 | Disparo artefacto | 53 | 1 | F4 |
| 06 | 5 | Disparo biológico | 41 | 1 | F3 |
| 07 | 6 | Impacto artefacto (cerrado) | 69 | 1 | A5 |
| 08 | 6 | Impacto artefacto (abierto) | 64 | 1 | E5 |
| 09 | 5 | Impacto disparo con bio | 29 | 1 | F2 |
| 10 | 4 | Impacto disparo con héroe | 33 | 1 | A2 |
| 11 | 2 | Impacto enemigo con héroe | 45 | 0 | A3 |
| 12 | 7 | Abrir puerta | 36 | 1 | C3 |
| 13 | 8 | Recoger objeto | 64 | 2 | E5 |
| 14 | 9 | Usar objeto | 64 | 2 | E5 |
| 15 | 10 | Menú - ESC | 72 | 0 | C6 |
| 16 | 10 | Menú - opción | 65 | 0 | F5 |
| 17 | 11 | Sonido texto | 55 (55-58) | 0 | G4 |
| 18 | 12 | Presionar fuego | 64 | 0 | E5 |
| 19 | 1 | Disparo héroe avanzado | 41 | 1 | F3 |

**Total efectos:** 329 bytes

### Distribución de Canales

- **Canal izquierdo (0):** Mayoría de FX
- **Canal central (1):** FX con ruido (evita conflictos con percusión de música)
- **Canal derecho (2):** FX de objetos (corta melodía principal)

> [!NOTE]
> **Conversión a SMS**
> 
> - **CPC:** AY-3-8912 (3 canales PSG)
> - **SMS:** SN76489 (4 canales PSG)
> - **Herramienta:** Arkos Tracker 2 → PSGlib

---

## 🎮 Gameplay y Diseño de Niveles

### Filosofía de Diseño

**No es un shooter puro:** El jugador debe usar estrategia, no solo destruir todo.

### Principios

1. **Estrategia sobre acción:** Encontrar el mejor enfoque para cada pantalla
2. **Rutas alternativas:** Múltiples caminos, no todos igualmente óptimos
3. **Protección inicial:** Punto de entrada siempre protegido o con tiempo para pensar
4. **Componente aventura:** Objetos para recoger y usar en lugares específicos
5. **Sin puntos de no retorno:** Siempre se puede volver atrás
6. **Mejora progresiva:** El jugador aprende y optimiza rutas con cada partida

### Feedback Visual

- **Daño al protagonista:** Respingo + tinta blanca + inmunidad temporal
- **Daño a enemigos:** Tinta blanca + FX específico
- **No siempre hay daño:** Algunos impactos no causan daño (importante para gameplay)

### Control del Protagonista

- **Control preciso:** Esencial para saltos
- **Control en el aire:** Dirección modificable durante el salto
- **Disparo en el aire:** Posible disparar mientras se salta
- **Disparo direccional:** Mantener disparo + dirección = disparo vertical/diagonal

### Objetos

- **Medikit:** Restaura vida completa
- **Tommy Gun:** Mayor alcance de disparo
- **Objetos de aventura:** Recoger y usar en lugares específicos

### Monólogo Interno

- **Pistas:** El protagonista ofrece pistas sobre acciones a realizar
- **Contexto:** Ayuda a entender la historia

---

## 🔧 Optimizaciones y Técnicas Avanzadas

### Compresión del Juego

**Problema:** Solo 150 bytes libres, sin espacio para intro

**Solución innovadora:**
1. Comprimir TODO el juego con Exomizer
2. Crear intro de 17KB
3. Al terminar intro, descomprimir juego sobre toda la memoria
4. Intro se sobrescribe (solo visible al cargar)

**Resultado:** Intro incluida sin cargas extra

### Gestión de Memoria

| Componente | Tamaño | Notas |
|------------|--------|-------|
| Tiles principales | ~4KB | 256 tiles de 4×8 px |
| Tiles secundarios | ~3KB | 192 tiles de 4×8 px |
| Supertiles | ~4KB | 230 definiciones |
| Pantallas | ~6.4KB | 51 × 126 bytes promedio |
| Música | ~1.8KB | 3 pistas |
| Efectos | 329 bytes | 19 efectos |
| Buffer enemigos | 3KB | Solo área predecible |
| Código + lógica | ~40KB | ASM optimizado |

### Beta Testing

**Perfiles de testers:**
1. **Técnico:** Encontrar bugs y reproducirlos
2. **Jugador avanzado:** Garantizar que se puede completar
3. **Jugador regular:** Feedback sobre dificultad

**Resultado:** 5 Release Candidates hasta la versión final

---

## 📋 Controles del Juego

### Esquemas Predefinidos

1. **Teclado OPQA:** O, P, Q, A (dirección/salto) + SPACE (disparo)
2. **Cursores:** Flechas (dirección/salto) + Z (disparo)
3. **Joystick/Pad:** Direcciones + BUTTON1 (disparo) + BUTTON2 (salto opcional)

### Controles Especiales

- **Control en salto:** Modificar dirección en el aire
- **Disparo en salto:** Presionar disparo mientras se salta
- **Disparo direccional:**
  - Vertical: DISPARO + ARRIBA
  - Diagonal arriba-izquierda: DISPARO + ARRIBA + IZQUIERDA
  - Diagonal arriba-derecha: DISPARO + ARRIBA + DERECHA

### Menú Contextual

- **ESC:** Pausar juego y abrir menú
- **Opciones:** CONTINUE (continuar) / EXIT (salir al menú principal)

---

## 🎯 Aplicabilidad al Port SMS

### Alta Prioridad

1. ✅ **Sistema de tiles/supertiles:** Perfectamente adaptable a SMS
2. ✅ **Lógica de IA:** Algoritmos portables directamente
3. ✅ **Efectos de paleta:** Implementables con DevKitSMS
4. ✅ **Control del protagonista:** Mismo sistema de estados

### Media Prioridad

1. ⚠️ **Sistema de sprites:** SMS usa hardware (más simple que CPC)
2. ⚠️ **Música:** Requiere conversión AY-3-8912 → SN76489
3. ⚠️ **Compresión:** SMS tiene más espacio (256KB vs 64KB)

### Baja Prioridad

1. ℹ️ **Interrupciones:** SMS usa VBlank (más simple que CPC)
2. ℹ️ **Buffer de fondo:** No necesario en SMS (sprites hardware)

---

## 📝 Lecciones Clave para el Port

### Ventajas del Port a SMS

1. **Sprites hardware:** No necesita captura/restauración de fondo
2. **Más memoria:** 256KB ROM vs 64KB CPC
3. **VDP automático:** Gestión de sprites simplificada
4. **Más colores:** 32 colores vs 16 del CPC

### Desafíos

1. **Velocidad CPU:** SMS ~10% más lenta (3.58 MHz vs 4 MHz)
2. **Resolución:** 256×192 vs 160×200 (ajustar scroll)
3. **Conversión de música:** Chips de sonido diferentes
4. **Paleta:** Reducir de 4096 colores a 64

### Recomendaciones

1. **Mantener filosofía de diseño:** Estrategia sobre acción
2. **Aprovechar sprites hardware:** Simplificar sistema de pintado
3. **Optimizar para 3.58 MHz:** Reducir sprites simultáneos si es necesario
4. **Usar sistema de supertiles:** Mantiene compresión de niveles
5. **Portar IA directamente:** Algoritmos ya optimizados para 8 bits

---

## 🔗 Referencias

- **Making-of completo:** `docs/making-of-extracted.txt`
- **Instrucciones completas:** `docs/instructions-extracted.txt`
- **Código fuente:** `operation-alexandra/project/`
- **Documentación de arquitectura:** `docs/arquitectura_cpc.md`

---

## 🎉 Conclusión

El Making-of revela que Operation Alexandra es un juego **meticulosamente optimizado** para 64KB con técnicas avanzadas de compresión, gestión de sprites por interrupciones y un sistema de IA sofisticado.

**Para el port a SMS:**
- ✅ La arquitectura es perfectamente portable
- ✅ Los sprites hardware simplifican el desarrollo
- ✅ La mayor memoria permite más flexibilidad
- ✅ El código fuente disponible garantiza fidelidad

El proyecto está **muy bien documentado** y el port será mucho más fiel gracias a esta información técnica detallada.
