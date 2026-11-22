# Instrucciones de Compilación

## 📋 Paso Final: Descargar DevKitSMS

Para compilar el proyecto necesitas la biblioteca DevKitSMS:

### 1. Descargar DevKitSMS

1. Ve a: **https://github.com/sverx/devkitsms**
2. Click en el botón verde **"Code"**
3. Click en **"Download ZIP"**
4. Guarda el archivo `devkitsms-master.zip`

### 2. Extraer DevKitSMS

1. Extrae el archivo ZIP
2. Copia la carpeta `devkitsms-master` a:
   ```
   D:\@MIS PROYECTOS\OPA_SMS\lib\devkitsms
   ```

**Estructura final debe ser:**
```
D:\@MIS PROYECTOS\OPA_SMS\
├── lib\
│   └── devkitsms\
│       ├── SMSlib.h
│       ├── SMSlib.lib
│       ├── crt0_sms.rel
│       └── ... (otros archivos)
├── src\
│   ├── main.c
│   ├── gfx_data.h
│   └── hero_sprite.c
├── tools\
│   ├── bin_to_sms.py
│   └── ihx2sms.py
├── build.bat
└── Makefile
```

### 3. Compilar el Proyecto

Una vez tengas DevKitSMS en su lugar, simplemente ejecuta:

```bash
build.bat
```

Esto hará:
1. ✅ Compilar `main.c` y `hero_sprite.c`
2. ✅ Enlazar con DevKitSMS
3. ✅ Convertir a formato SMS
4. ✅ Abrir automáticamente en el emulador

### 4. ¡Ver el Resultado!

Deberías ver:
- Pantalla negra
- Sprite del protagonista (24×24 píxeles)
- Puedes moverlo con las flechas del teclado o joystick

---

## 🎮 Controles

- **Flechas / D-Pad:** Mover al protagonista
- **Botón 1:** Disparar (aún no implementado)
- **Botón 2:** Saltar (aún no implementado)

---

## 🐛 Solución de Problemas

### Error: "DevKitSMS not found"
- Verifica que la carpeta `lib\devkitsms` existe
- Verifica que contiene `SMSlib.h`, `SMSlib.lib` y `crt0_sms.rel`

### Error de compilación
- Asegúrate de que SDCC está en el PATH
- Ejecuta `sdcc --version` para verificar

### El emulador no abre
- Asocia los archivos .sms con tu emulador
- O abre manualmente: `bin\operation_alexandra.sms`

---

## 📝 Siguientes Pasos

Una vez funcione el prototipo:
1. Implementar sistema de salto
2. Añadir sistema de disparo
3. Implementar colisiones con tiles
4. Cargar el primer nivel
5. Añadir enemigos

---

## 🔗 Enlaces Útiles

- **DevKitSMS:** https://github.com/sverx/devkitsms
- **Documentación:** https://github.com/sverx/devkitsms/wiki
- **Ejemplos:** https://github.com/sverx/devkitsms/tree/master/examples
