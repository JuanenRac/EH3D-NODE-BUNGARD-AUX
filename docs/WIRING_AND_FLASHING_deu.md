# EH3D-NODE-BUNGARD-AUX: Anleitung zum Verdrahten und Flashen

[English](WIRING_AND_FLASHING.md) · [Español](WIRING_AND_FLASHING_spa.md) · **Deutsch** · [Français](WIRING_AND_FLASHING_fra.md) · [Italiano](WIRING_AND_FLASHING_ita.md) · [日本語](WIRING_AND_FLASHING_jpn.md) · [中文](WIRING_AND_FLASHING_zho.md) · [Português](WIRING_AND_FLASHING_por.md)

[Benutzerhandbuch](USER_MANUAL_deu.md)

> **Nichts, was hier beschrieben ist, wurde an einer Platine, einem Modul oder einer Maschine erprobt.** Alles stammt aus dem Quellcode, seinen Einstellungen und den veröffentlichten Dateien. Jeden Pin mit dem Schaltplan der Platine und einem Messgerät prüfen, das Werkzeug entfernen und eine Hand am Netzschalter halten. Nichts davon ist ein Sicherheitssystem.

*Ohne Prüfung durch Muttersprachler übersetzt; maßgeblich ist die englische Seite.*

Dieser Knoten sitzt am Bohrkopf: Kamera, Laser-Abstandssensor, Spindeldrehzahl und -temperatur, Schutzausgang.

## 1. Was benötigt wird

- Eine ESP32-S3-Platine: **s3-eth** (Waveshare ESP32-S3-ETH, W5500, Kabel) oder **s3-wifi** (ESP32-S3-WROOM-1 N16R8, nur WLAN). 16 MB Flash und Octal-PSRAM. Ein Image gilt nur für eine Platine.
- Ein USB-Datenkabel und ein Rechner mit Python.
- Eine Kamera OV2640 oder OV5640; optional Laser VL53L1X, Drehzahlsensor, Temperatursensor, Ring mit acht WS2812-LEDs und Relais oder Optokoppler für den Schutzausgang.

## 2. Platine und Versorgung

Die Platine über USB-C oder ihren 5-V-Pin versorgen; die Ethernet-Platine auch per PoE, wenn sie den PoE-Teil hat. Nie PoE und 5 V gleichzeitig.

Kamera- und W5500-Pins des Builds sind die der Waveshare ESP32-S3-ETH. Das `s3-wifi`-Image nutzt dieselben Kamerapins: dort selbst verdrahten und jeden prüfen (GPIO 48 treibt zudem die LED der Platine).

## 3. Verdrahtung: Ein- und Ausgänge

**Die veröffentlichten Images haben keinen Pin für Laser, Drehzahlsensor, Temperatursensor, Schutzausgang und LED-Ring (alle `-1`).** Damit können nur Netzwerk, Oberfläche und Kamera arbeiten. Für den Rest aus dem Quellcode bauen und die Pins setzen (siehe Flashen).

| Teil | GPIO |
|---|---|
| W5500 (s3-eth) | MOSI 11, MISO 12, SCLK 13, CS 14, INT 10, RST 9 |
| Kamera | XCLK 3, SIOD 48, SIOC 47, VSYNC 1, HREF 2, PCLK 39, D0-D7 41 45 46 42 40 38 15 18 |

| Teil | Build-Einstellung (alle -1) | Hinweise |
|---|---|---|
| Laser (VL53L1X) | AUX_I2C_SDA, AUX_I2C_SCL | 3.3 V |
| Drehzahlsensor | AUX_RPM_GPIO / AUX_RPM_ANALOG_GPIO | 3.3 V; ADC1: GPIO 1-10 |
| DS18B20 | AUX_ONEWIRE_GPIO | 4.7 kΩ → 3.3 V |
| NTC | AUX_NTC_GPIO | ADC |
| MLX90614 | AUX_I2C_SDA, AUX_I2C_SCL | I2C |
| Schutzausgang | AUX_PROTECT_GPIO | High = Lauf erlaubt; Relais oder Optokoppler |
| LED-Ring | AUX_LIGHT_GPIO | 5 V, 330 Ω, 470 µF |

## 4. Physischer Stopp

- **Dieser Knoten hat keinen Stoppeingang.** Der Hardware-Stopp der Maschine bleibt unverändert.
- Der Schutzausgang ist nur High, solange die Spindel laufen darf, und Low beim Start und wenn der Knoten nicht läuft. Über ein Relais oder einen Optokoppler, der stromlos selbst öffnet, in die Stoppleitung einschleifen.
- Er ist eine Hilfe, keine Sicherheitsfunktion.

## 5. Flashen

Die folgenden Befehle verwenden die `s3-eth`-Datei. Für die WLAN-Platine `s3-eth` durch `s3-wifi` ersetzen.

`eh3d-node-bungard-aux-0.1.5-s3-eth-complete.bin` und `eh3d-node-bungard-aux-0.1.5-s3-eth-complete.bin.sha256` aus dem [neuesten Release](https://github.com/JuanenRac/EH3D-NODE-BUNGARD-AUX/releases/latest) in einen Ordner laden (0.1.5 beim Schreiben; die neuesten Namen verwenden).

Den Download in PowerShell prüfen. Beide Werte müssen gleich sein, sonst die Datei nicht verwenden.

```powershell
(Get-FileHash .\eh3d-node-bungard-aux-0.1.5-s3-eth-complete.bin -Algorithm SHA256).Hash.ToLower()
Get-Content .\eh3d-node-bungard-aux-0.1.5-s3-eth-complete.bin.sha256
```

esptool installieren, die Platine mit einem USB-Datenkabel anschließen und den Port im Geräte-Manager suchen (`COM5` ist ein Beispiel). Erscheint der Port nicht: BOOT halten, RESET drücken, BOOT loslassen. `flash_id` muss antworten, bevor geschrieben wird.

```powershell
py -m pip install esptool
py -m esptool --chip esp32s3 -p COM5 flash_id
py -m esptool --chip esp32s3 -p COM5 write_flash 0x0 eh3d-node-bungard-aux-0.1.5-s3-eth-complete.bin
```

Die Datei `-complete.bin` kommt an die Adresse `0x0` und **überschreibt gespeicherte Einstellungen und Benutzer**. `-app.bin` ist nur für die Seite Firmware der Oberfläche, wenn der Knoten läuft.

Die `.sig`-Dateien sind die Signaturen, die die Firmware bei ihren eigenen Updates prüft; beim Flashen per Kabel werden sie nicht geprüft, also SHA-256 kontrollieren.

Für Sensoren und Ausgänge in einer Kopie des Repositorys mit ESP-IDF 5.5.5 bauen, die Pins im Menü `EH3D Bungard AUX` setzen und flashen (ersetzt das veröffentlichte Image):

```powershell
idf.py -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.board.s3-eth" set-target esp32s3
idf.py menuconfig
idf.py -p COM5 build flash
```

### Abbilder ohne Platinenmarke und Wiederherstellung per Kabel

Ab der Version nach 0.1.8 weist der Knoten jedes Firmware-Abbild zurück, das seine Platine nicht nennt (`wrong_firmware`): eine aus dem Panel gesendete Datei, eine Version von GitHub, ein von EH3D-SERVER gesendetes Abbild und den Start des anderen Slots. **Die bereits veröffentlichten Abbilder (bis 0.1.8) tragen keine Marke und werden abgelehnt**, ein Knoten mit der neuen Firmware kann also aus dem Panel nicht zu ihnen zurück. Ein Knoten mit älterer Firmware wird wie gewohnt auf die neue aktualisiert.

Um ein altes Abbild zurückzuspielen oder einen Knoten wiederherzustellen, der sich nicht über das Netz aktualisieren lässt, nimm das Kabel: Schreibe die `-complete.bin` deiner Platine mit den Befehlen oben (`write_flash 0x0`). Das Kabel prüft die Marke nicht. Gespeicherte Einstellungen und Benutzer werden überschrieben, exportiere die Einstellungen also vorher, falls der Knoten noch antwortet. Nicht an einer Platine erprobt.

## 6. Erster Start

Log und Einrichtungscode erscheinen am **nativen USB-Port** des Chips (GPIO 19/20), 115200 Baud, in jedem seriellen Monitor. Bei zwei USB-Buchsen die native verwenden, nicht die der USB-Seriell-Brücke.

1. Seriellen Monitor öffnen und die Platine zurücksetzen. Solange es keinen Benutzer gibt, wird der Code alle 15 Sekunden ausgegeben.
2. Mit dem WLAN `EH3D-SETUP-xxxxxx` verbinden; sein Passwort ist der Code.
3. `http://192.168.4.1/` öffnen, den Code eingeben und den Administrator anlegen.
4. Zugang (Kabel oder das zu nutzende WLAN) und Namen des Knotens wählen.
5. Auf der Seite Kopf das Zugriffstoken (8 bis 64 Zeichen), das `stream_password` der Kamera und die eingebauten Sensoren einstellen.

BOOT innerhalb der ersten 30 Sekunden nach dem Einschalten 8 Sekunden halten löscht Einstellungen und Benutzer.

## 7. Prüfen

- Das serielle Log zeigt `EH3D-NODE-BUNGARD-AUX` und die Version.
- `http://ADRESSE/api/status` antwortet ohne Token: Messwerte und Selbsttest mit Codes.
- `/stream` zeigt die Kamera (mit Token); RTSP und ONVIF erst nach Setzen von `stream_password`.
- Mit verdrahtetem Schutzausgang: messen, dass er bei ausgeschaltetem Knoten Low ist.
- Nur lesender Selbsttest vom Rechner aus:

```powershell
python tools/selftest.py --host NODE --token TOKEN --user admin --password PASS
```

## 8. Was nicht bekannt ist

- Die Pins für Sensoren und Ausgänge auf einer echten Platine: keiner ist gewählt.
- Kein Sensortreiber ist gelaufen und es wurde nie gemessen.
- Die Montage am Kopf und der Strombedarf von Kamera und LEDs.
