# ESP32 que se programa solo desde GitHub

Subes `programa.h` → GitHub Actions lo compila → GitHub Pages publica el `.bin` → cada ESP32 lo detecta, lo instala y se reinicia.

## Puesta en marcha (una sola vez)

1. En `firmware/config.h` escribe tu usuario de GitHub y el nombre del repositorio.
2. Crea en GitHub un repositorio **público** con ese nombre y rama `main`, y sube todo el contenido de esta carpeta, incluida `.github`.
3. En **Settings → Pages → Source**, elige **GitHub Actions**.
4. En **Actions → Compilar y publicar**, pulsa **Run workflow**. Es normal que un primer intento anterior al paso 3 salga en rojo.
5. En el Arduino IDE, abre `firmware/firmware.ino` e instala la placa **esp32 by Espressif 3.3.13** o superior.
6. Elige **ESP32 Dev Module** y **Partition Scheme → Minimal SPIFFS (1.9MB APP with OTA)**. Cárgalo por USB.
7. Abre el Monitor Serie a 115200 con "Nueva línea" y escribe tu red WiFi y la clave. Se guardan en el ESP32, nunca en GitHub.

El ESP32 arranca en v0 y se actualiza solo a la versión publicada. Ya puedes quitar el cable.

## Uso

Abre `https://TU_USUARIO.github.io/TU_REPO/`, pulsa **Subir programa.h**, arrastra el archivo y confirma con **Commit changes**. El archivo debe llamarse exactamente `programa.h`.

Tu código usa `programaSetup()` y `programaLoop()` en vez de `setup()` y `loop()`. Hay cuatro programas de prueba en `ejemplos/`.

- **Librerías:** agrégalas en `firmware/librerias.txt`.
- **Otra placa (S3, C3…):** cambia `FQBN` en `.github/workflows/publicar.yml`.
- **Cambiar de WiFi:** mantén BOOT 5 segundos y repite el paso 7.

## Qué pasa cuando algo falla

| Falla | Resultado |
|---|---|
| El `.h` no compila | No se publica nada; las placas siguen igual |
| La descarga llega dañada | El SHA-256 no coincide y se descarta |
| El programa se cae al arrancar | Vuelve a la versión anterior y no reintenta esa versión |
| No llega a WiFi o al servidor en 2 minutos | También vuelve a la versión anterior |

## Seguridad

La conexión valida el certificado HTTPS. El SHA-256 detecta daños, pero no reemplaza una firma: quien pueda escribir en el repositorio puede programar tus placas. Activa la verificación en dos pasos en GitHub. Para un producto comercial, añade firmware firmado y Secure Boot. El código y el `.bin` son públicos: no pongas claves en ellos.
