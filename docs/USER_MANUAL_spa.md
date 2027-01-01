# EH3D-NODE-BUNGARD-AUX: manual de usuario

[English](USER_MANUAL.md) · **Español** · [Deutsch](USER_MANUAL_deu.md) · [Français](USER_MANUAL_fra.md) · [Italiano](USER_MANUAL_ita.md) · [日本語](USER_MANUAL_jpn.md) · [中文](USER_MANUAL_zho.md) · [Português](USER_MANUAL_por.md)

**[Guía de cableado y grabación](WIRING_AND_FLASHING_spa.md)**

Firmware para un ESP32-S3 montado en el cabezal de una taladradora Bungard CCD: mide la altura de la mesa con un sensor de distancia láser, muestra el trabajo con una cámara (MJPEG, RTSP, ONVIF) y un anillo de LED, lee velocidad y temperatura del husillo y abre una salida de protección cuando el husillo no debe girar.

Estado: reglas probadas en un ordenador, el firmware compila. **Nunca se ha grabado ni ejecutado en una placa; nunca se ha tomado una medida.**

## Cableado

**Todos los pines y conexiones siguientes son los que define el código. Ninguno se ha comprobado en una placa real: considérelos sin confirmar y verifíquelos con el esquema de su placa y con un polímetro.**

Los valores de cámara y W5500 son los de la Waveshare ESP32-S3-ETH. Todos los pines de sensores y salidas valen `-1` (sin cablear) hasta que los fije en el panel (página del cabezal, «Pines del cabezal»); los pines se guardan en el nodo, sobreviven a una actualización y se aplican tras reiniciar. Una imagen compilada por usted puede partir de los pines de `idf.py menuconfig` (menú `EH3D Bungard AUX`).

| Pieza | Conexión | Significado |
|---|---|---|
| Red por cable | W5500 SPI: MOSI 11, MISO 12, SCLK 13, CS 14, INT 10, RST 9 | Solo en `s3-eth`; `s3-wifi` usa Wi-Fi. |
| Cámara | XCLK 3, SDA 48, SCL 47, VSYNC 1, HREF 2, PCLK 39, D0-D7 41 45 46 42 40 38 15 18 | OV2640 u OV5640 (los tamaños grandes necesitan PSRAM). |
| Láser | I2C: AUX_I2C_SDA, AUX_I2C_SCL = -1 | VL53L1X. En esa placa la cámara ocupa GPIO 41 y 42, por eso los pines I2C están sin fijar. |
| Sensor de velocidad | AUX_RPM_GPIO / AUX_RPM_ANALOG_GPIO = -1 | Sensor hall o disco ranurado. |
| Temperatura | AUX_ONEWIRE_GPIO / AUX_NTC_GPIO / I2C = -1 | DS18B20, divisor NTC o MLX90614. |
| Salida de protección | AUX_PROTECT_GPIO = -1 | Alta solo mientras el husillo puede girar. Cablear a la línea de paro con un relé u optoacoplador que abra sin alimentación. |
| Anillo de LED | AUX_LIGHT_GPIO = -1 | Ocho WS2812 en un hilo de datos. |

## Puesta en marcha

1. Obtenga la imagen de su placa (`s3-eth` o `s3-wifi`) de la release o constrúyala con ESP-IDF 5.5.5. `-complete.bin` se graba en la dirección 0 por cable; `-app.bin` es la que admite el panel. Ninguna imagen se ha grabado aún en una placa.
2. Si construye la imagen, fije antes los pines de su placa en menuconfig.
3. En la página del cabezal ponga el token de acceso (8 a 64 caracteres), `stream_password` para la cámara y los sensores que haya montado.
4. Un nodo sin usuarios abre la red Wi-Fi `EH3D-SETUP-xxxxxx`. Su contraseña es el código de configuración, que solo aparece en la consola USB (se repite cada 15 s).
5. Conéctese a ella, abra `http://192.168.4.1/`, introduzca el código y cree el administrador.
6. Configure la conexión (cable o la Wi-Fi a la que unirse) y el nombre del nodo.

Mantener BOOT 8 s dentro de los primeros 30 s tras encender borra ajustes y usuarios.

## Panel web

HTTP en el puerto 80 y HTTPS en el 443 con un certificado que el propio nodo genera (modo `http`, `both` o `https`; por defecto `both`). Ocho idiomas. Roles: administrador (todo) y lector (solo lee). Las contraseñas erróneas se frenan y se rechazan las peticiones desde redes no permitidas (`admin_sources`). En el modo `https` el HTTP sin cifrar solo redirige: ninguna ruta que pida un token o una clave responde por él, y si el servidor HTTPS no puede arrancar, el panel sigue en HTTP para poder repararlo pero las rutas de programa quedan cerradas. Un programa que solo habla HTTP, EH3D-SERVER entre ellos, ya no puede leer el estado ni las medidas. ONVIF y la foto se anuncian como `https://` con el certificado propio del nodo, que muchos visores rechazan. Para eso usa `both`. El vídeo RTSP no es HTTP y no cambia. El modo web y `admin_sources` no tienen campo en el panel: solo se cambian por la API.

| Página | Significado |
|---|---|
| Summary / Overview | Estado en vivo de cámara, láser, velocidad, temperatura, protección y autocomprobación. |
| Head | Todos los ajustes de cámara, vídeo, láser, husillo, luz y protección; medir, calibrar el láser y reconocer la salida de protección. |
| Network / Wi-Fi | Ethernet o Wi-Fi, DHCP o dirección fija, nombre de equipo, punto de acceso, redes de reserva. |
| Users | Crear, cambiar y borrar usuarios y roles; cambiar la propia contraseña (8 a 64 caracteres). |
| Firmware / Update | Las dos ranuras de firmware; subir una imagen, instalar desde la release de GitHub, cambiar o copiar ranura. |
| Log | El registro del nodo. |
| System | Reinicio, borrado de fábrica, reinicio periódico, zona horaria y NTP, exportar e importar ajustes (la exportación contiene secretos: guárdela en privado). Cualquier reinicio que pide una persona (reiniciar, restablecer de fábrica, otra ranura, subir un firmware o instalarlo de GitHub) se rechaza mientras el husillo gira o la salida de protección está retenida; el reinicio periódico espera. |
| Help / About | Un tema de ayuda por cada página. |

**Algunas cosas piden la contraseña otra vez.** La sesión abierta no basta para: crear un usuario, cambiar cualquier contraseña (también la propia), hacer administrador a alguien, restablecer el nodo de fábrica ni cambiar `protect_output`, `protect_latch`, `temp_sensor`, `temp_rom`, `temp_critical_c`, `temp_stale_ms`, `temp_warn_c`, `temp_hysteresis_c`, `ntc_*`, `rpm_enabled`, `rpm_max`, `rpm_pulses_per_rev`, `rpm_stale_ms`, `rpm_hysteresis`, `rpm_require_pulses`, `rpm_start_ms`, `spindle_run_*`, `rpm_input`, `rpm_edge`, `rpm_auto_threshold`, `rpm_threshold_*`, `stream_brake_*`, o activar `stream_allow_plain`, `laser_calibration_enabled` o `allow_unsigned_upload`. El nodo pide la contraseña de quien ha iniciado sesión y la comprueba él mismo (`password_again` en el cuerpo de la petición; `current` al cambiar la contraseña propia). Las contraseñas erróneas cuentan para el mismo límite que el inicio de sesión, y la contraseña nunca se guarda ni se registra. También la piden exportar la configuración (el archivo lleva los secretos; `POST /api/v1/config/export`), borrar un usuario, cambiar el token de acceso (`token`, `stream_user`, `stream_password`) y cambiar un ajuste de red (`uplink`, `ip.*`, `ap.*`, `sta.*`, `node.id`, `node.hostname`, `web.*`, `address`, `port`, `rtsp_port`, `rtsp_enabled`, `onvif_enabled`). Los demás ajustes se guardan como antes, igual que quitar un permiso. También la pide al activar `server_update_enabled` o `aux_token_in_query` y al cambiar `server_update_key`.

## Interfaces

`/api/status` siempre responde. El resto necesita el token como `Authorization: Bearer` (`?token=` solo se lee con `aux_token_in_query` activado, apagado de fábrica: una dirección puede quedar en registros). Detalles en CONTRACT.md.

**Actualización enviada por EH3D-SERVER** (apagada de fábrica): `GET /api/v1/server-update` y `POST /api/v1/server-update/image`, sin inicio de sesión. Cada petición lleva una prueba hecha con la clave de este nodo y un número de un solo uso. La imagen solo se instala con la firma de las releases, para esta placa y más nueva, y se rechaza mientras el husillo gira o la salida de protección está retenida. En el modo `https` estas dos rutas responden solo por HTTPS: registra el nodo en EH3D-SERVER con el esquema `https` y confirma la huella de su certificado. Solo probado en un ordenador.

| Petición | Significado |
|---|---|
| `GET /api/status` | Todas las lecturas y la autocomprobación. |
| `POST /api/measure?samples=N` | Altura de la mesa: mediana de varias lecturas. |
| `GET /stream` | MJPEG hasta que el visor cierre. |
| `GET /api/snapshot` | Un JPEG. |
| `GET\|POST /api/light` | Estado o cambio del anillo (`on`, `level`, `tone`, `color`, `sectors`, `cue`, `cue_ms`). |
| `POST /api/laser/calibrate?kind=offset\|xtalk\|reset&mm=N` | Calibrar el láser contra un blanco plano (10 a 4000 mm); solo si está permitido. |
| `POST /api/protect/ack` | Liberar una salida de protección retenida. |
| `rtsp://ADDRESS:554/stream1 + ONVIF` | Acceso a cámara con `stream_user` y `stream_password`; sin contraseña no se sirve nada. |

API del panel (usuario identificado):

```text
GET  /api/v1/session status wifi/scan config head head/status users log ota/progress ota/copy ota/check
POST /api/v1/setup login logout users config/export reboot factory-reset time head/measure head/laser/calibrate head/protect/ack ota ota/signature ota/switch ota/copy ota/install ota/check
PUT  /api/v1/config head account
```

## Ajustes

Se editan en el panel; las claves son las de `head.cfg.example`, que las lista todas.

| Clave | Por defecto | Significado |
|---|---|---|
| `name` | `bungard-aux` | Nombre del nodo. |
| `address` | — | Se guarda pero no se aplica: la dirección se fija en la página Red (`ip.*`). |
| `port` | `80` | Se guarda pero no se aplica: el panel y ONVIF responden en el puerto 80 (443 en HTTPS). |
| `token` | — | Token para medir y ver la cámara. |
| `camera_enabled / camera_model` | `on / auto` | Cámara activa y modelo. |
| `camera_width x camera_height` | `640 x 480` | Tamaño máximo deseado. |
| `rtsp_enabled / rtsp_port / onvif_enabled` | `on / 554 / on` | Servidores de vídeo. |
| `stream_user / stream_password` | `viewer / —` | Acceso a la cámara. |
| `stream_allow_plain` | `off` | Permitir Basic y contraseñas en claro. |
| `stream_brake_tries` | `5` | Accesos erróneos antes de bloquear un origen. |
| `laser_samples / laser_offset_mm` | `7 / 0` | Lecturas por medida y desplazamiento sobre la punta. |
| `laser_range_min_mm - laser_range_max_mm` | `20 - 400` | Distancia fiable, mm. |
| `laser_sigma_max_mm` | `0.15` | Dispersión máxima admitida, mm. El sensor del nodo da milímetros enteros, así que una dispersión de hasta 1 mm se admite siempre y nunca se informa una menor de 0,29 mm. |
| `laser_calibration_enabled` | `off` | Permitir calibrar el láser. |
| `rpm_pulses_per_rev / rpm_max` | `1 / 65000` | Pulsos por vuelta y velocidad de alarma. |
| `rpm_input` | `digital` | Entrada `digital` o `analog`. |
| `temp_sensor` | `none` | `none`, `ds18b20`, `ntc` o `mlx90614`. |
| `temp_warn_c / temp_critical_c / temp_hysteresis_c` | `55 / 70 / 3` | Aviso, crítico e histéresis, °C. |
| `protect_output / protect_latch` | `on / off` | Salida de protección y si queda abierta hasta reconocerla. |
| `light_level / light_max_level / light_auto_off_s` | `60 / 80 / 600` | Nivel inicial, techo, apagado automático. |
| `allow_unsigned_upload` | `off` | Aceptar imagen subida sin firma (solo banco). |
| `server_update_enabled` | `off` | Aceptar una actualización enviada por EH3D-SERVER. |
| `server_update_key` | - | Clave que EH3D-SERVER creó para este nodo, 64 caracteres hexadecimales; solo escritura. |
| `aux_token_in_query` | `off` | Aceptar el token de acceso en la dirección (`?token=`). |

## Seguridad y comportamiento de parada

- La salida de protección está baja al arrancar y siempre que el nodo no funcione; un corte o un fallo abre la línea de paro.
- Se abre por exceso de velocidad, temperatura crítica o un sensor de temperatura activo y mudo. Con `protect_latch` queda abierta hasta reconocerla.
- Con `temp_sensor = none` o sin sensor de velocidad, esas causas no se vigilan.
- La calibración cambia todas las lecturas y está apagada hasta que un administrador la permita.
- La cámara usa Digest por defecto; los accesos erróneos se frenan.
- **La salida de protección es una ayuda, no una función de seguridad.** Mantenga el paro físico de la máquina tal como está.

## Códigos de error

Códigos de autocomprobación (en `selfcheck_codes`; el veredicto es `ok`, `warn` o `fail`):

| Código | Gravedad | Significado |
|---|---|---|
| `AUX-C01` | fail | Cámara activada que no arrancó. |
| `AUX-L01` | info | Sin lectura láser desde el arranque. |
| `AUX-L02` | fail | Fallo del láser. |
| `AUX-L03` | warn | Última lectura demasiado antigua. |
| `AUX-L04` | warn | Señal débil o mucha dispersión. |
| `AUX-L05` | info | Calibración permitida. |
| `AUX-R01` | warn | Pulsos de velocidad con ruido. |
| `AUX-R02` | fail | Por encima de `rpm_max`. |
| `AUX-R03` | fail | Ordenado girar desde hace más de `rpm_start_ms` y lee 0 rpm. Necesita la entrada de marcha (`spindle_run_gpio`); con `rpm_require_pulses` además se abre la protección (`no_pulses`) y sigue abierta hasta que se retira la orden. |
| `AUX-R04` | fail | Medida de velocidad activada sin pin. |
| `AUX-T01` | fail | El sensor de temperatura no da lectura. |
| `AUX-T02` | warn | Husillo templado. |
| `AUX-T03` | fail | Husillo caliente. |
| `AUX-T04` | warn | Varios sensores y ninguno elegido (`temp_rom`). |
| `AUX-P01` | warn | Salida de protección desactivada. |
| `AUX-P02` | warn | Salida de protección abierta. |
| `AUX-P03` | fail | Salida de protección activada sin pin. |
| `AUX-S01` | warn | Anillo de LED no encontrado. |
| `AUX-S02` | warn | Sin token. |
| `AUX-S03` | info | RTSP/ONVIF activos sin contraseña. |
| `AUX-U01` | warn | Se aceptan subidas sin firma (ajuste de banco). |

Respuestas de las peticiones:

| Código | Significado |
|---|---|
| `too_few / too_noisy / out_of_range / no_readings` | La medida no sirve (`why`). |
| `too_fast / hot / sensor_silent / no_pulses` | Por qué está abierta la protección. |
| `409 still_active` | La causa sigue presente. |
| `400 bad_request + key` | Una palabra no encaja. |
| `503 no camera / no picture / no_light` | No está la cámara o el anillo. |

Rechazos del panel web:

| Código | Significado |
|---|---|
| `403 outside_network` | La petición viene de una red no permitida. |
| `403 forbidden` | Su rol no puede hacer esto. |
| `429 too_many_attempts` | Demasiadas contraseñas erróneas; espere `wait_s` segundos. |
| `403 password_again` | Esta acción pide la contraseña otra vez. |
| `403 wrong_password` | La contraseña repetida es incorrecta. |
| `invalid` | Algún ajuste es erróneo; `problems` nombra cada campo. |
| `422 would_lock_out` | La nueva lista de redes permitidas le dejaría fuera. |
| `409 not_newer` | La imagen no es más nueva que la que está en marcha. |
| `wrong_firmware` | La imagen es de otra placa, o no dice su placa (imagen antigua). |

## Solución de problemas

| Síntoma | Qué revisar o hacer |
|---|---|
| `AUX-C01` o sin imagen. | Revise los pines de cámara en menuconfig, el modelo y la PSRAM. |
| El láser nunca lee. | Fije los pines I2C (vienen sin fijar), revise alimentación y `laser_enabled`. |
| La protección sigue abierta. | Lea `protect_reason` y `protect_latched`; quite la causa y reconozca. |
| RTSP rechaza el reproductor. | Ponga `stream_password`; el reproductor debe usar Digest; revise `admin_sources`. |
| Medidas rechazadas como `too_noisy`. | Limpie el sensor, blanco plano y mate, revise el montaje. |
| 403 o 429 en los programas. | Origen fuera de `admin_sources` o frenado por tokens erróneos: espere. |

## Límites

- Un solo punto láser: la inclinación exige varias medidas.
- El nodo no graba vídeo.
- El nodo solo abre la línea de paro; quien detiene la máquina es la unidad de control.
- Solo red de taller de confianza.

## Sin probar en hardware

Cámara, láser, sensores de temperatura y velocidad, anillo de LED, salida de protección, Ethernet, Wi-Fi, panel web y actualización: nada ha funcionado en una placa. El panel se ejercitó en un navegador contra un nodo simulado.

En la primera placa siga HARDWARE_CHECKLIST.md.
