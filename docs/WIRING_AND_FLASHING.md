# EH3D-NODE-BUNGARD-AUX: wiring and flashing guide

**English** · [Español](WIRING_AND_FLASHING_spa.md) · [Deutsch](WIRING_AND_FLASHING_deu.md) · [Français](WIRING_AND_FLASHING_fra.md) · [Italiano](WIRING_AND_FLASHING_ita.md) · [日本語](WIRING_AND_FLASHING_jpn.md) · [中文](WIRING_AND_FLASHING_zho.md) · [Português](WIRING_AND_FLASHING_por.md)

[User manual](USER_MANUAL.md)

> **Nothing described here has been tried on a board, a module or a machine.** Everything comes from the source code, its settings and the published files. Check every pin against the schematic of your board and with a meter, take the tool out and keep a hand on the mains switch. None of this is a safety system.

This node sits on the drill head: camera, laser distance sensor, spindle speed and temperature, protect output.

## 1. What you need

- An ESP32-S3 board: **s3-eth** (Waveshare ESP32-S3-ETH, W5500, cable) or **s3-wifi** (ESP32-S3-WROOM-1 N16R8, Wi-Fi only). 16 MB flash and octal PSRAM. An image is for one board only.
- A USB data cable and a computer with Python.
- An OV2640 or OV5640 camera; optionally a VL53L1X laser, a spindle speed sensor, a temperature sensor, a ring of eight WS2812 LEDs and a relay or opto-coupler for the protect output.

## 2. Board and power

Power the board by USB-C or its 5 V pin; the Ethernet board can also take PoE if it has the PoE part. Never PoE and 5 V at the same time.

The camera and W5500 pins of the build are those of the Waveshare ESP32-S3-ETH. The `s3-wifi` image uses the same camera pins: on that board you have to wire them yourself and check each one (GPIO 48 also drives its on-board LED).

## 3. Wiring: inputs and outputs

**The published images have no pin for the laser, the speed sensor, the temperature sensor, the protect output or the LED ring (all `-1`).** With the published files only the network, the panel and the camera can work. For the rest, build from source and set the pins (see Flashing).

| Part | GPIO |
|---|---|
| W5500 (s3-eth) | MOSI 11, MISO 12, SCLK 13, CS 14, INT 10, RST 9 |
| Camera | XCLK 3, SIOD 48, SIOC 47, VSYNC 1, HREF 2, PCLK 39, D0-D7 41 45 46 42 40 38 15 18 |

| Part | Build setting (all -1) | Notes |
|---|---|---|
| Laser (VL53L1X) | AUX_I2C_SDA, AUX_I2C_SCL | 3.3 V |
| Spindle speed sensor | AUX_RPM_GPIO / AUX_RPM_ANALOG_GPIO | 3.3 V; ADC1: GPIO 1-10 |
| DS18B20 | AUX_ONEWIRE_GPIO | 4.7 kΩ → 3.3 V |
| NTC | AUX_NTC_GPIO | ADC |
| MLX90614 | AUX_I2C_SDA, AUX_I2C_SCL | I2C |
| Protect output | AUX_PROTECT_GPIO | high = may run; relay or opto-coupler |
| LED ring | AUX_LIGHT_GPIO | 5 V, 330 Ω, 470 µF |

## 4. Physical stop

- **This node has no stop input.** The hardware stop of the machine stays as it is.
- The protect output is high only while the spindle may run and low at start and whenever the node is not running. Wire it into the stop line through a relay or opto-coupler that opens by itself without power.
- It is a help, not a safety function.

## 5. Flashing

The commands below use the `s3-eth` file. For the Wi-Fi board replace `s3-eth` with `s3-wifi`.

Download `eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin` and `eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin.sha256` into one folder from the [latest release](https://github.com/JuanenRac/EH3D-NODE-BUNGARD-AUX/releases/latest) (0.2.0 when this was written; use the newest names).

Check the download in PowerShell. The two values must be equal; if not, do not use the file.

```powershell
(Get-FileHash .\eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin -Algorithm SHA256).Hash.ToLower()
Get-Content .\eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin.sha256
```

Install esptool, connect the board with a USB data cable and find its port in Device Manager (`COM5` below is an example). If the port does not appear, hold BOOT, press RESET and release BOOT. `flash_id` must answer before you write anything.

```powershell
py -m pip install esptool
py -m esptool --chip esp32s3 -p COM5 flash_id
py -m esptool --chip esp32s3 -p COM5 write_flash 0x0 eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin
```

The `-complete.bin` file goes to address `0x0` and **overwrites the stored settings and users**. The `-app.bin` file is only for the Firmware page of the panel, once the node runs.

The `.sig` files are the signatures that the firmware checks in its own updates; flashing by cable does not check them, so check the SHA-256.

To use the sensors and outputs, build with ESP-IDF 5.5.5 in a copy of the repository, set the pins in the menu `EH3D Bungard AUX` and flash (this replaces the published image):

```powershell
idf.py -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.board.s3-eth" set-target esp32s3
idf.py menuconfig
idf.py -p COM5 build flash
```

### Images with no board mark, and recovery by cable

From the release after 0.1.8 on, the node refuses every firmware image that does not name its board (`wrong_firmware`): a file sent from the panel, a release from GitHub, an image sent by EH3D-SERVER and the start of the other slot. **The images already published (up to 0.1.8) carry no mark and are refused**, so a node with the new firmware cannot go back to them from the panel. A node that still runs an older firmware is updated to the new one as usual.

To put an older image back, or to recover a node that cannot be updated over the network, use the cable: write the `-complete.bin` of your board with the commands above (`write_flash 0x0`). The cable does not check the mark. It overwrites the stored settings and users, so export the settings first if the node still answers. Not tried on a board.

## 6. First start

The log and the set-up code come out on the **native USB port** of the chip (GPIO 19/20), 115200 baud, in any serial monitor. On a board with two USB sockets use the native one, not the USB-to-serial bridge.

1. Open the serial monitor and reset the board. While there is no user, the set-up code is printed every 15 seconds.
2. Join the Wi-Fi network `EH3D-SETUP-xxxxxx`; its password is the set-up code.
3. Open `http://192.168.4.1/`, enter the code and create the administrator.
4. Choose the way in (cable or the Wi-Fi to join) and the name of the node.
5. On the page Head set the access token (8 to 64 characters), the `stream_password` of the camera and the sensors you fitted.

Holding BOOT for 8 seconds within the first 30 seconds after power-up erases settings and users.

## 7. How to check it

- The serial log shows the name `EH3D-NODE-BUNGARD-AUX` and the version.
- `http://ADDRESS/api/status` answers without a token: readings and the self-check verdict with its codes.
- `/stream` shows the camera (with the token); RTSP and ONVIF only after `stream_password` is set.
- With the protect output wired: check with a meter that it is low with the node off.
- Read-only self-test from a computer:

```powershell
python tools/selftest.py --host NODE --token TOKEN --user admin --password PASS
```

## 8. What is not known

- The pins for the sensors and outputs on any real board: none has been chosen.
- No sensor driver has run and no measurement has ever been taken.
- The mounting on the drill head and the power the camera and the LEDs need.
