# EH3D-NODE-BUNGARD-AUX: user manual

**English** · [Español](USER_MANUAL_spa.md) · [Deutsch](USER_MANUAL_deu.md) · [Français](USER_MANUAL_fra.md) · [Italiano](USER_MANUAL_ita.md) · [日本語](USER_MANUAL_jpn.md) · [中文](USER_MANUAL_zho.md) · [Português](USER_MANUAL_por.md)

**[Wiring and flashing guide](WIRING_AND_FLASHING.md)**

Firmware for an ESP32-S3 mounted on the head of a Bungard CCD drill: it measures the height of the table with a laser distance sensor, shows the work through a camera (MJPEG, RTSP, ONVIF) with a ring of LEDs, reads spindle speed and temperature and opens a protect output when the spindle must not run.

Status: rules tested on a computer, firmware builds. **It has never been flashed or run on a board; no measure has ever been taken.**

## Wiring

**All pins and connections below are the ones the code defines. None has been checked on a real board: treat every one as unconfirmed and verify it against the schematic of your board and with a meter.**

Camera and W5500 defaults are those of the Waveshare ESP32-S3-ETH. Every sensor and output pin is `-1` (not wired) until you set it in the panel (Head page, "Pins of the head"); the pins are kept in the node, survive an update and take effect after a restart. An image you build yourself may start with the pins of `idf.py menuconfig` (menu `EH3D Bungard AUX`).

| Part | Connection | Meaning |
|---|---|---|
| Wired network | W5500 SPI: MOSI 11, MISO 12, SCLK 13, CS 14, INT 10, RST 9 | Only on `s3-eth`; `s3-wifi` uses Wi-Fi. |
| Camera | XCLK 3, SDA 48, SCL 47, VSYNC 1, HREF 2, PCLK 39, D0-D7 41 45 46 42 40 38 15 18 | OV2640 or OV5640 (large sizes need PSRAM). |
| Laser | I2C: AUX_I2C_SDA, AUX_I2C_SCL = -1 | VL53L1X. On that board the camera takes GPIO 41 and 42, so the I2C pins are unset. |
| Speed sensor | AUX_RPM_GPIO / AUX_RPM_ANALOG_GPIO = -1 | Hall sensor or slotted disc. |
| Temperature | AUX_ONEWIRE_GPIO / AUX_NTC_GPIO / I2C = -1 | DS18B20, NTC divider or MLX90614. |
| Protect output | AUX_PROTECT_GPIO = -1 | High only while the spindle may run. Wire into the stop line through a relay or opto-coupler that opens without power. |
| LED ring | AUX_LIGHT_GPIO = -1 | Eight WS2812 on one data wire. |

## First setup

1. Get the image of your board (`s3-eth` or `s3-wifi`) from the release or build it with ESP-IDF 5.5.5. `-complete.bin` is written at address 0 by cable; `-app.bin` is the one the panel takes. No image has been flashed to a board yet.
2. If you build the image yourself, set the pins of your board in menuconfig first.
3. On the page Head set the access token (8 to 64 characters), the `stream_password` for the camera and the sensors you fitted.
4. A node with no user opens the Wi-Fi network `EH3D-SETUP-xxxxxx`. Its password is the set-up code, shown only on the USB console (repeated every 15 s).
5. Join it, open `http://192.168.4.1/`, enter the code and create the administrator.
6. Set the way in (cable or the Wi-Fi to join) and the name of the node.

Holding BOOT for 8 s within the first 30 s after power-up erases settings and users.

## Web panel

HTTP on port 80 and HTTPS on 443 with a certificate the node makes for itself (mode `http`, `both` or `https`; `both` by default). Eight languages. Roles: administrator (everything) and viewer (reads). Wrong passwords are slowed down, and requests from outside the allowed networks (`admin_sources`) are refused. In `https` mode plain HTTP only redirects: no route that asks for a token or a key answers over it, and if the HTTPS server cannot start, the panel stays on plain HTTP to be repaired while the routes of the programs stay closed. A program that speaks HTTP alone, EH3D-SERVER among them, can no longer read the state or the measures. ONVIF and the snapshot are announced as `https://` with the node's own certificate, which many viewers refuse. Use `both` for those. The RTSP video is not HTTP and does not change. The web mode and `admin_sources` have no field in the panel: they are changed only through the API.

| Page | Meaning |
|---|---|
| Summary / Overview | Live state of camera, laser, speed, temperature, protect output and self-check. |
| Head | All settings of the camera, streams, laser, spindle, light and protection; measure, laser calibration and acknowledging the protect output. |
| Network / Wi-Fi | Ethernet or Wi-Fi, DHCP or fixed address, host name, access point, backup networks. |
| Users | Create, change and delete users and roles; change your own password (8 to 64 characters). |
| Firmware / Update | The two firmware slots; upload an image, install from the GitHub release, switch or copy a slot. |
| Log | The log of the node. |
| System | Restart, factory reset, periodic restart, time zone and NTP, export and import of settings (the export holds secrets: keep it private). Every restart a person asks for (restart, factory reset, another slot, a firmware upload or an installation from GitHub) is refused while the spindle turns or the protect output is held; the periodic restart waits. |
| Help / About | A help topic for each page. |

**Some things ask for the password again.** An open session alone is not enough for: creating a user, changing any password (your own too), making somebody an administrator, resetting the node to factory settings, or changing `protect_output`, `protect_latch`, `temp_sensor`, `temp_rom`, `temp_critical_c`, `temp_stale_ms`, `temp_warn_c`, `temp_hysteresis_c`, `ntc_*`, `rpm_enabled`, `rpm_max`, `rpm_pulses_per_rev`, `rpm_stale_ms`, `rpm_hysteresis`, `rpm_require_pulses`, `rpm_start_ms`, `spindle_run_*`, `rpm_input`, `rpm_edge`, `rpm_auto_threshold`, `rpm_threshold_*`, `stream_brake_*`, or switching on `stream_allow_plain`, `laser_calibration_enabled` or `allow_unsigned_upload`. The node asks for the password of the person signed in and checks it itself (`password_again` in the body of the request; `current` when you change your own password). Wrong passwords count against the same limit as the sign-in, and the password is never stored or logged. It also asks to export the settings (the file holds the secrets; `POST /api/v1/config/export`), to delete a user, to change the access token (`token`, `stream_user`, `stream_password`) and to change a network setting (`uplink`, `ip.*`, `ap.*`, `sta.*`, `node.id`, `node.hostname`, `web.*`, `address`, `port`, `rtsp_port`, `rtsp_enabled`, `onvif_enabled`). Every other setting is saved as before, and so is taking a right away. It is also asked to switch on `server_update_enabled` or `aux_token_in_query` and to change `server_update_key`.

## Interfaces

`/api/status` is always answered. The other requests need the token as `Authorization: Bearer` (`?token=` is read only with `aux_token_in_query` on, off from the factory: an address may end up in logs). Details in CONTRACT.md.

**Update sent by EH3D-SERVER** (off from the factory): `GET /api/v1/server-update` and `POST /api/v1/server-update/image`, with no sign-in. Each request carries a proof made with the key of this node and a single-use nonce. The image is installed only with the signature of the releases, for this board and newer, and it is refused while the spindle turns or the protect output is held. In `https` mode these two routes answer over HTTPS only: register the node in EH3D-SERVER with the scheme `https` and confirm the fingerprint of its certificate. Tested on a computer only.

| Request | Meaning |
|---|---|
| `GET /api/status` | All readings and the self-check. |
| `POST /api/measure?samples=N` | Table height: median of several readings. |
| `GET /stream` | MJPEG until the viewer closes. |
| `GET /api/snapshot` | One JPEG. |
| `GET\|POST /api/light` | State or change of the ring (`on`, `level`, `tone`, `color`, `sectors`, `cue`, `cue_ms`). |
| `POST /api/laser/calibrate?kind=offset\|xtalk\|reset&mm=N` | Calibrate the laser at a flat target (10 to 4000 mm); only if allowed. |
| `POST /api/protect/ack` | Release a latched protect output. |
| `rtsp://ADDRESS:554/stream1 + ONVIF` | Camera login with `stream_user` and `stream_password`; nothing is served without a password. |

Panel API (signed-in user):

```text
GET  /api/v1/session status wifi/scan config head head/status users log ota/progress ota/copy ota/check
POST /api/v1/setup login logout users config/export reboot factory-reset time head/measure head/laser/calibrate head/protect/ack ota ota/signature ota/switch ota/copy ota/install ota/check
PUT  /api/v1/config head account
```

## Settings

Edited on the panel; the keys are those of `head.cfg.example`, which lists all of them.

| Key | Default | Meaning |
|---|---|---|
| `name` | `bungard-aux` | Name of the node. |
| `address` | — | Stored but not applied: the address is set on the Network page (`ip.*`). |
| `port` | `80` | Stored but not applied: the panel and ONVIF answer on port 80 (443 for HTTPS). |
| `token` | — | Token for measuring and camera. |
| `camera_enabled / camera_model` | `on / auto` | Camera on and model. |
| `camera_width x camera_height` | `640 x 480` | Largest size wanted. |
| `rtsp_enabled / rtsp_port / onvif_enabled` | `on / 554 / on` | Video servers. |
| `stream_user / stream_password` | `viewer / —` | Camera login. |
| `stream_allow_plain` | `off` | Allow Basic and plain passwords. |
| `stream_brake_tries` | `5` | Wrong logins before a source is blocked. |
| `laser_samples / laser_offset_mm` | `7 / 0` | Readings per measure and offset above the tool tip. |
| `laser_range_min_mm - laser_range_max_mm` | `20 - 400` | Trusted distance, mm. |
| `laser_sigma_max_mm` | `0.15` | Largest spread accepted, mm. The sensor of the node gives whole millimetres, so a spread of up to 1 mm is always accepted and none below 0.29 mm is reported. |
| `laser_calibration_enabled` | `off` | Allow laser calibration. |
| `rpm_pulses_per_rev / rpm_max` | `1 / 65000` | Pulses per turn and alarm speed. |
| `rpm_input` | `digital` | `digital` or `analog` input. |
| `temp_sensor` | `none` | `none`, `ds18b20`, `ntc` or `mlx90614`. |
| `temp_warn_c / temp_critical_c / temp_hysteresis_c` | `55 / 70 / 3` | Warning, critical and hysteresis, °C. |
| `protect_output / protect_latch` | `on / off` | Protect output and whether it stays open until acknowledged. |
| `light_level / light_max_level / light_auto_off_s` | `60 / 80 / 600` | Start level, ceiling, switch-off time. |
| `allow_unsigned_upload` | `off` | Accept an unsigned uploaded image (bench only). |
| `server_update_enabled` | `off` | Accept an update sent by EH3D-SERVER. |
| `server_update_key` | - | Key EH3D-SERVER made for this node, 64 hex characters; write-only. |
| `aux_token_in_query` | `off` | Accept the access token in the address (`?token=`). |

## Safety and stop behaviour

- The protect output is low at start and whenever the node is not running; a power loss or crash opens the stop line.
- It opens on overspeed, critical temperature or a temperature sensor that is on but silent. With `protect_latch` it stays open until acknowledged.
- With `temp_sensor = none` or no speed sensor, those causes are not watched.
- Calibration changes every reading and is off until an administrator allows it.
- Camera logins use Digest by default; wrong logins are braked.
- **The protect output is a help, not a safety function.** Keep the hardware stop of the machine as it is.

## Error codes

Self-check codes (in `selfcheck_codes`; the verdict is `ok`, `warn` or `fail`):

| Code | Severity | Meaning |
|---|---|---|
| `AUX-C01` | fail | Camera on but did not start. |
| `AUX-L01` | info | No laser reading since start. |
| `AUX-L02` | fail | Laser fault. |
| `AUX-L03` | warn | Last reading too old. |
| `AUX-L04` | warn | Weak signal or high spread. |
| `AUX-L05` | info | Calibration allowed. |
| `AUX-R01` | warn | Noisy speed pulses. |
| `AUX-R02` | fail | Above `rpm_max`. |
| `AUX-R03` | fail | Ordered to turn for longer than `rpm_start_ms` and reads 0 rpm. Needs the run input (`spindle_run_gpio`); with `rpm_require_pulses` the protect output also opens (`no_pulses`) and stays open until the order is removed. |
| `AUX-R04` | fail | Speed measurement on with no pin. |
| `AUX-T01` | fail | Temperature sensor gives no reading. |
| `AUX-T02` | warn | Spindle warm. |
| `AUX-T03` | fail | Spindle hot. |
| `AUX-T04` | warn | Several sensors and none chosen (`temp_rom`). |
| `AUX-P01` | warn | Protect output switched off. |
| `AUX-P02` | warn | Protect output open. |
| `AUX-P03` | fail | Protect output on with no pin. |
| `AUX-S01` | warn | LED ring not found. |
| `AUX-S02` | warn | No token. |
| `AUX-S03` | info | RTSP/ONVIF on without password. |
| `AUX-U01` | warn | Unsigned uploads accepted (bench setting). |

Answers of the requests:

| Code | Meaning |
|---|---|
| `too_few / too_noisy / out_of_range / no_readings` | The measure is not usable (`why`). |
| `too_fast / hot / sensor_silent / no_pulses` | Why the protect output is open. |
| `409 still_active` | The cause is still there. |
| `400 bad_request + key` | A word does not fit. |
| `503 no camera / no picture / no_light` | The camera or the ring is not there. |

Refusals of the web panel:

| Code | Meaning |
|---|---|
| `403 outside_network` | The request comes from a network that is not allowed. |
| `403 forbidden` | Your role may not do this. |
| `429 too_many_attempts` | Too many wrong passwords; wait `wait_s` seconds. |
| `403 password_again` | This action needs the password again. |
| `403 wrong_password` | The password given again is wrong. |
| `invalid` | Some setting is wrong; `problems` names each field. |
| `422 would_lock_out` | The new list of allowed networks would shut you out. |
| `409 not_newer` | The image is not newer than the running one. |
| `wrong_firmware` | The image is for another board, or it names no board (an older image). |

## Troubleshooting

| Symptom | What to check or do |
|---|---|
| `AUX-C01` or no picture. | Check the camera pins in menuconfig, the model and PSRAM. |
| The laser never reads. | Set the I2C pins (they are unset by default), check power and `laser_enabled`. |
| Protect output stays open. | Read `protect_reason` and `protect_latched`; remove the cause, then acknowledge. |
| RTSP refuses the player. | Set `stream_password`; the player must use Digest; check `admin_sources`. |
| Measures are refused as `too_noisy`. | Clean the sensor, flat matt target, check mounting. |
| 403 or 429 on the programs. | Source outside `admin_sources`, or braked after wrong tokens: wait. |

## Limits

- One laser point: tilt needs several measures.
- The node does not record video.
- The node only opens the stop line; the control unit stops the machine.
- Trusted workshop network only.

## Not tried on hardware

Camera, laser, temperature sensors, speed sensor, LED ring, protect output, Ethernet, Wi-Fi, web panel and update: none has run on a board. The panel was exercised against a mock node in a browser.

Follow HARDWARE_CHECKLIST.md on the first board.
