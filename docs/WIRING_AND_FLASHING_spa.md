# EH3D-NODE-BUNGARD-AUX: guía de cableado y grabación

[English](WIRING_AND_FLASHING.md) · **Español** · [Deutsch](WIRING_AND_FLASHING_deu.md) · [Français](WIRING_AND_FLASHING_fra.md) · [Italiano](WIRING_AND_FLASHING_ita.md) · [日本語](WIRING_AND_FLASHING_jpn.md) · [中文](WIRING_AND_FLASHING_zho.md) · [Português](WIRING_AND_FLASHING_por.md)

[Manual de usuario](USER_MANUAL_spa.md)

> **Nada de lo que se describe aquí se ha probado en una placa, un módulo ni una máquina.** Todo sale del código fuente, de sus ajustes y de los archivos publicados. Compruebe cada pin con el esquema de su placa y con un polímetro, quite la herramienta y tenga una mano en el interruptor general. Nada de esto es un sistema de seguridad.

*Traducción sin revisión de un hablante nativo; la referencia es la página en inglés.*

Este nodo va en el cabezal de taladro: cámara, sensor láser de distancia, velocidad y temperatura del husillo y salida de protección.

## 1. Qué necesita

- Una placa ESP32-S3: **s3-eth** (Waveshare ESP32-S3-ETH, W5500, cable) o **s3-wifi** (ESP32-S3-WROOM-1 N16R8, solo Wi-Fi). 16 MB de flash y PSRAM octal. Cada imagen es para una sola placa.
- Un cable USB de datos y un ordenador con Python.
- Una cámara OV2640 u OV5640; opcionalmente un láser VL53L1X, un sensor de velocidad del husillo, un sensor de temperatura, un anillo de ocho LED WS2812 y un relé u optoacoplador para la salida de protección.

## 2. Placa y alimentación

Alimente la placa por USB-C o por su pin de 5 V; la placa Ethernet también admite PoE si lleva el módulo PoE. Nunca PoE y 5 V a la vez.

Los pines de cámara y W5500 de la compilación son los de la Waveshare ESP32-S3-ETH. La imagen `s3-wifi` usa los mismos pines de cámara: en esa placa hay que cablearlos a mano y comprobar cada uno (el GPIO 48 además gobierna su LED).

## 3. Cableado: entradas y salidas

**Las imágenes publicadas no tienen pin para el láser, el sensor de velocidad, el de temperatura, la salida de protección ni el anillo de LED (todos `-1`).** Con los archivos publicados solo pueden funcionar la red, el panel y la cámara. Para el resto, compile desde el código y fije los pines (véase Grabación).

| Parte | GPIO |
|---|---|
| W5500 (s3-eth) | MOSI 11, MISO 12, SCLK 13, CS 14, INT 10, RST 9 |
| Cámara | XCLK 3, SIOD 48, SIOC 47, VSYNC 1, HREF 2, PCLK 39, D0-D7 41 45 46 42 40 38 15 18 |

| Parte | Ajuste de compilación (todos -1) | Notas |
|---|---|---|
| Láser (VL53L1X) | AUX_I2C_SDA, AUX_I2C_SCL | 3.3 V |
| Sensor de velocidad del husillo | AUX_RPM_GPIO / AUX_RPM_ANALOG_GPIO | 3.3 V; ADC1: GPIO 1-10 |
| DS18B20 | AUX_ONEWIRE_GPIO | 4.7 kΩ → 3.3 V |
| NTC | AUX_NTC_GPIO | ADC |
| MLX90614 | AUX_I2C_SDA, AUX_I2C_SCL | I2C |
| Salida de protección | AUX_PROTECT_GPIO | alto = puede girar; relé u optoacoplador |
| Anillo de LED | AUX_LIGHT_GPIO | 5 V, 330 Ω, 470 µF |

## 4. Parada física

- **Este nodo no tiene entrada de parada.** La parada física de la máquina se queda como está.
- La salida de protección está en alto solo mientras el husillo puede girar, y en bajo al arrancar y siempre que el nodo no funcione. Intercálela en la línea de parada mediante un relé u optoacoplador que se abra solo sin corriente.
- Es una ayuda, no una función de seguridad.

## 5. Grabación del firmware

Las órdenes siguientes usan el archivo `s3-eth`. Para la placa Wi-Fi cambie `s3-eth` por `s3-wifi`.

Descargue `eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin` y `eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin.sha256` en una misma carpeta desde la [última release](https://github.com/JuanenRac/EH3D-NODE-BUNGARD-AUX/releases/latest) (0.2.0 al escribir esto; use los nombres más recientes).

Compruebe la descarga en PowerShell. Los dos valores deben ser iguales; si no, no use el archivo.

```powershell
(Get-FileHash .\eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin -Algorithm SHA256).Hash.ToLower()
Get-Content .\eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin.sha256
```

Instale esptool, conecte la placa con un cable USB de datos y busque su puerto en el Administrador de dispositivos (`COM5` es un ejemplo). Si el puerto no aparece, mantenga BOOT, pulse RESET y suelte BOOT. `flash_id` debe responder antes de grabar nada.

```powershell
py -m pip install esptool
py -m esptool --chip esp32s3 -p COM5 flash_id
py -m esptool --chip esp32s3 -p COM5 write_flash 0x0 eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin
```

El archivo `-complete.bin` se graba en la dirección `0x0` y **borra los ajustes y usuarios guardados**. El `-app.bin` es solo para la página Firmware del panel, con el nodo ya funcionando.

Los archivos `.sig` son las firmas que el firmware comprueba en sus propias actualizaciones; la grabación por cable no las comprueba, así que compruebe el SHA-256.

Para usar sensores y salidas, compile con ESP-IDF 5.5.5 en una copia del repositorio, fije los pines en el menú `EH3D Bungard AUX` y grabe (sustituye a la imagen publicada):

```powershell
idf.py -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.board.s3-eth" set-target esp32s3
idf.py menuconfig
idf.py -p COM5 build flash
```

### Imágenes sin marca de placa y recuperación por cable

A partir de la versión siguiente a la 0.1.8, el nodo rechaza toda imagen de firmware que no diga su placa (`wrong_firmware`): un fichero enviado desde el panel, una versión de GitHub, una imagen enviada por EH3D-SERVER y el arranque de la otra ranura. **Las imágenes ya publicadas (hasta la 0.1.8) no llevan marca y se rechazan**, así que un nodo con el firmware nuevo no puede volver a ellas desde el panel. Un nodo con un firmware anterior se actualiza al nuevo como siempre.

Para volver a una imagen antigua, o recuperar un nodo que no se puede actualizar por la red, usa el cable: graba el `-complete.bin` de tu placa con las órdenes de arriba (`write_flash 0x0`). El cable no comprueba la marca. Sobrescribe los ajustes y usuarios guardados, así que exporta antes los ajustes si el nodo aún responde. No probado en una placa.

## 6. Primer arranque

El registro y el código de instalación salen por el **puerto USB nativo** del chip (GPIO 19/20), a 115200 baudios, en cualquier monitor serie. En una placa con dos tomas USB use la nativa, no la del puente USB-serie.

1. Abra el monitor serie y reinicie la placa. Mientras no haya usuario, el código de instalación se escribe cada 15 segundos.
2. Conéctese a la red Wi-Fi `EH3D-SETUP-xxxxxx`; su contraseña es ese código.
3. Abra `http://192.168.4.1/`, escriba el código y cree el administrador.
4. Elija la vía de acceso (cable o la Wi-Fi a la que unirse) y el nombre del nodo.
5. En la página Cabezal ponga el token de acceso (8 a 64 caracteres), el `stream_password` de la cámara y los sensores que haya montado.

Mantener BOOT 8 segundos dentro de los primeros 30 segundos tras dar corriente borra ajustes y usuarios.

## 7. Cómo comprobarlo

- El registro serie muestra el nombre `EH3D-NODE-BUNGARD-AUX` y la versión.
- `http://DIRECCIÓN/api/status` responde sin token: lecturas y veredicto del autodiagnóstico con sus códigos.
- `/stream` muestra la cámara (con el token); RTSP y ONVIF solo tras fijar `stream_password`.
- Con la salida de protección cableada: compruebe con el polímetro que está en bajo con el nodo apagado.
- Autoprueba de solo lectura desde un ordenador:

```powershell
python tools/selftest.py --host NODE --token TOKEN --user admin --password PASS
```

## 8. Lo que no se sabe

- Los pines de sensores y salidas en una placa real: no se ha elegido ninguno.
- Ningún controlador de sensor se ha ejecutado y nunca se ha tomado una medida.
- El montaje en el cabezal y la corriente que necesitan la cámara y los LED.
