# EH3D-NODE-BUNGARD-AUX: Benutzerhandbuch

[English](USER_MANUAL.md) · [Español](USER_MANUAL_spa.md) · **Deutsch** · [Français](USER_MANUAL_fra.md) · [Italiano](USER_MANUAL_ita.md) · [日本語](USER_MANUAL_jpn.md) · [中文](USER_MANUAL_zho.md) · [Português](USER_MANUAL_por.md)

**[Anleitung zum Verdrahten und Flashen](WIRING_AND_FLASHING_deu.md)**

Firmware für einen ESP32-S3 am Kopf einer Bungard-CCD-Bohrmaschine: misst die Tischhöhe mit einem Laser-Abstandssensor, zeigt die Arbeit über eine Kamera (MJPEG, RTSP, ONVIF) mit LED-Ring, liest Drehzahl und Temperatur der Spindel und öffnet einen Schutzausgang, wenn die Spindel nicht laufen darf.

Stand: Regeln am Rechner getestet, Firmware baut. **Nie auf eine Platine geschrieben oder ausgeführt; noch keine Messung.**

## Verdrahtung

**Alle folgenden Pins und Verbindungen sind die im Code festgelegten. Keine wurde an einer echten Platine geprüft: als unbestätigt behandeln und mit Schaltplan und Messgerät kontrollieren.**

Vorgaben für Kamera und W5500 entsprechen dem Waveshare ESP32-S3-ETH. Alle Sensor- und Ausgangspins sind `-1` (nicht verdrahtet), bis Sie sie im Panel setzen (Seite des Kopfes, „Pins des Kopfes“); die Pins werden im Knoten gespeichert, bleiben bei einem Update erhalten und gelten nach einem Neustart. Ein selbst gebautes Image kann mit den Pins aus `idf.py menuconfig` (Menü `EH3D Bungard AUX`) starten.

| Teil | Anschluss | Bedeutung |
|---|---|---|
| Kabelnetz | W5500 SPI: MOSI 11, MISO 12, SCLK 13, CS 14, INT 10, RST 9 | Nur bei `s3-eth`; `s3-wifi` nutzt WLAN. |
| Kamera | XCLK 3, SDA 48, SCL 47, VSYNC 1, HREF 2, PCLK 39, D0-D7 41 45 46 42 40 38 15 18 | OV2640 oder OV5640 (große Formate brauchen PSRAM). |
| Laser | I2C: AUX_I2C_SDA, AUX_I2C_SCL = -1 | VL53L1X. Auf dieser Platine belegt die Kamera GPIO 41 und 42, daher sind die I2C-Pins nicht gesetzt. |
| Drehzahlsensor | AUX_RPM_GPIO / AUX_RPM_ANALOG_GPIO = -1 | Hallsensor oder Schlitzscheibe. |
| Temperatur | AUX_ONEWIRE_GPIO / AUX_NTC_GPIO / I2C = -1 | DS18B20, NTC-Teiler oder MLX90614. |
| Schutzausgang | AUX_PROTECT_GPIO = -1 | Nur High, solange die Spindel laufen darf. Über Relais oder Optokoppler, die stromlos öffnen, in die Stoppleitung. |
| LED-Ring | AUX_LIGHT_GPIO = -1 | Acht WS2812 an einer Datenleitung. |

## Erste Einrichtung

1. Das Abbild Ihrer Platine (`s3-eth` oder `s3-wifi`) aus dem Release holen oder mit ESP-IDF 5.5.5 bauen. `-complete.bin` wird per Kabel an Adresse 0 geschrieben, `-app.bin` nimmt die Oberfläche an. Noch wurde kein Abbild auf eine Platine geschrieben.
2. Beim Selbstbau zuerst die Pins Ihrer Platine in menuconfig setzen.
3. Auf der Seite Kopf das Zugriffstoken (8 bis 64 Zeichen), `stream_password` für die Kamera und die montierten Sensoren einstellen.
4. Ein Knoten ohne Benutzer öffnet das WLAN `EH3D-SETUP-xxxxxx`. Sein Passwort ist der Einrichtungscode, der nur auf der USB-Konsole erscheint (alle 15 s wiederholt).
5. Verbinden, `http://192.168.4.1/` öffnen, Code eingeben und den Administrator anlegen.
6. Zugangsweg (Kabel oder WLAN) und Namen des Knotens einstellen.

BOOT 8 s lang in den ersten 30 s nach dem Einschalten halten löscht Einstellungen und Benutzer.

## Web-Oberfläche

HTTP auf Port 80 und HTTPS auf 443 mit einem selbst erzeugten Zertifikat (Modus `http`, `both` oder `https`; Vorgabe `both`). Acht Sprachen. Rollen: Administrator (alles) und Betrachter (nur lesen). Falsche Passwörter werden gebremst, Anfragen aus nicht erlaubten Netzen (`admin_sources`) abgelehnt. Im Modus `https` leitet unverschlüsseltes HTTP nur um: Keine Route, die ein Token oder einen Schlüssel verlangt, antwortet darüber, und wenn der HTTPS-Server nicht starten kann, bleibt die Oberfläche zur Reparatur auf HTTP, die Routen der Programme bleiben aber geschlossen. Ein Programm, das nur HTTP spricht, auch EH3D-SERVER, kann Zustand und Messwerte nicht mehr lesen. ONVIF und das Foto werden als `https://` mit dem eigenen Zertifikat des Knotens angekündigt, das viele Betrachter ablehnen. Dafür `both` verwenden. Das RTSP-Video ist kein HTTP und ändert sich nicht. Für den Web-Modus und `admin_sources` gibt es im Panel kein Feld: Sie werden nur über die API geändert.

| Seite | Bedeutung |
|---|---|
| Summary / Overview | Live-Zustand von Kamera, Laser, Drehzahl, Temperatur, Schutzausgang und Selbstprüfung. |
| Head | Alle Einstellungen zu Kamera, Video, Laser, Spindel, Licht und Schutz; messen, Laser kalibrieren, Schutzausgang quittieren. |
| Network / Wi-Fi | Ethernet oder WLAN, DHCP oder feste Adresse, Hostname, Zugangspunkt, Ersatznetze. |
| Users | Benutzer und Rollen anlegen, ändern, löschen; eigenes Passwort ändern (8 bis 64 Zeichen). |
| Firmware / Update | Die zwei Firmware-Slots; Abbild hochladen, aus dem GitHub-Release installieren, Slot wechseln oder kopieren. |
| Log | Das Protokoll des Knotens. |
| System | Neustart, Werksreset, periodischer Neustart, Zeitzone und NTP, Einstellungen exportieren und importieren (der Export enthält Geheimnisse: privat halten). Jeder von einer Person verlangte Neustart (Neustart, Werksreset, anderer Slot, Firmware-Upload oder Installation von GitHub) wird abgelehnt, solange die Spindel dreht oder der Schutzausgang verriegelt ist; der periodische Neustart wartet. |
| Help / About | Ein Hilfethema je Seite. |

**Manches verlangt das Passwort erneut.** Eine offene Sitzung allein genügt nicht, um: einen Benutzer anzulegen, irgendein Passwort zu ändern (auch das eigene), jemanden zum Administrator zu machen, den Knoten auf Werkseinstellungen zurückzusetzen oder Folgendes zu ändern: `protect_output`, `protect_latch`, `temp_sensor`, `temp_rom`, `temp_critical_c`, `temp_stale_ms`, `temp_warn_c`, `temp_hysteresis_c`, `ntc_*`, `rpm_enabled`, `rpm_max`, `rpm_pulses_per_rev`, `rpm_stale_ms`, `rpm_hysteresis`, `rpm_require_pulses`, `rpm_start_ms`, `spindle_run_*`, `rpm_input`, `rpm_edge`, `rpm_auto_threshold`, `rpm_threshold_*`, `stream_brake_*` oder das Einschalten von `stream_allow_plain`, `laser_calibration_enabled` oder `allow_unsigned_upload`. Der Knoten verlangt das Passwort der angemeldeten Person und prüft es selbst (`password_again` im Inhalt der Anfrage; `current` beim Ändern des eigenen Passworts). Falsche Passwörter zählen für dieselbe Grenze wie bei der Anmeldung, und das Passwort wird nie gespeichert oder protokolliert. Es wird auch verlangt, um die Einstellungen zu exportieren (die Datei enthält die Geheimnisse; `POST /api/v1/config/export`), einen Benutzer zu löschen, das Zugriffstoken (`token`, `stream_user`, `stream_password`) oder eine Netzwerkeinstellung (`uplink`, `ip.*`, `ap.*`, `sta.*`, `node.id`, `node.hostname`, `web.*`, `address`, `port`, `rtsp_port`, `rtsp_enabled`, `onvif_enabled`) zu ändern. Alle anderen Einstellungen werden wie bisher gespeichert, ebenso das Entziehen eines Rechts. Es wird auch zum Einschalten von `server_update_enabled` oder `aux_token_in_query` und zum Ändern von `server_update_key` verlangt.

## Schnittstellen

`/api/status` antwortet immer. Sonst ist das Token als `Authorization: Bearer` nötig (`?token=` wird nur mit eingeschaltetem `aux_token_in_query` gelesen, ab Werk aus: eine Adresse kann in Protokollen landen). Einzelheiten in CONTRACT.md.

**Von EH3D-SERVER gesendetes Update** (ab Werk aus): `GET /api/v1/server-update` und `POST /api/v1/server-update/image`, ohne Anmeldung. Jede Anfrage trägt einen Nachweis mit dem Schlüssel dieses Knotens und einer einmal gültigen Nonce. Das Abbild wird nur mit der Signatur der Releases, für diese Platine und wenn neuer installiert, und abgelehnt, solange die Spindel dreht oder der Schutzausgang gehalten wird. Im Modus `https` antworten diese zwei Routen nur über HTTPS: Den Knoten in EH3D-SERVER mit dem Schema `https` eintragen und den Fingerabdruck seines Zertifikats bestätigen. Nur auf einem Rechner getestet.

| Anfrage | Bedeutung |
|---|---|
| `GET /api/status` | Alle Messwerte und die Selbstprüfung. |
| `POST /api/measure?samples=N` | Tischhöhe: Median mehrerer Werte. |
| `GET /stream` | MJPEG, bis der Betrachter schließt. |
| `GET /api/snapshot` | Ein JPEG. |
| `GET\|POST /api/light` | Zustand oder Änderung des Rings (`on`, `level`, `tone`, `color`, `sectors`, `cue`, `cue_ms`). |
| `POST /api/laser/calibrate?kind=offset\|xtalk\|reset&mm=N` | Laser an ebenem Ziel kalibrieren (10 bis 4000 mm); nur wenn erlaubt. |
| `POST /api/protect/ack` | Gehaltenen Schutzausgang lösen. |
| `rtsp://ADDRESS:554/stream1 + ONVIF` | Kameraanmeldung mit `stream_user` und `stream_password`; ohne Passwort wird nichts geliefert. |

API der Oberfläche (angemeldeter Benutzer):

```text
GET  /api/v1/session status wifi/scan config head head/status users log ota/progress ota/copy ota/check
POST /api/v1/setup login logout users config/export reboot factory-reset time head/measure head/laser/calibrate head/protect/ack ota ota/signature ota/switch ota/copy ota/install ota/check
PUT  /api/v1/config head account
```

## Einstellungen

In der Oberfläche bearbeitet; die Schlüssel sind die aus `head.cfg.example`, dort vollständig aufgeführt.

| Schlüssel | Vorgabe | Bedeutung |
|---|---|---|
| `name` | `bungard-aux` | Name des Knotens. |
| `address` | — | Gespeichert, aber nicht angewendet: Die Adresse wird auf der Seite Netzwerk eingestellt (`ip.*`). |
| `port` | `80` | Gespeichert, aber nicht angewendet: Panel und ONVIF antworten auf Port 80 (443 für HTTPS). |
| `token` | — | Token für Messung und Kamera. |
| `camera_enabled / camera_model` | `on / auto` | Kamera an und Modell. |
| `camera_width x camera_height` | `640 x 480` | Größtes gewünschtes Format. |
| `rtsp_enabled / rtsp_port / onvif_enabled` | `on / 554 / on` | Videoserver. |
| `stream_user / stream_password` | `viewer / —` | Kameraanmeldung. |
| `stream_allow_plain` | `off` | Basic und Klartextpasswörter erlauben. |
| `stream_brake_tries` | `5` | Fehlanmeldungen bis zur Sperre. |
| `laser_samples / laser_offset_mm` | `7 / 0` | Werte je Messung und Versatz über der Werkzeugspitze. |
| `laser_range_min_mm - laser_range_max_mm` | `20 - 400` | Vertrauter Abstand, mm. |
| `laser_sigma_max_mm` | `0.15` | Größte erlaubte Streuung, mm. Der Sensor des Knotens liefert ganze Millimeter; eine Streuung bis 1 mm wird daher immer angenommen und keine unter 0,29 mm gemeldet. |
| `laser_calibration_enabled` | `off` | Laserkalibrierung erlauben. |
| `rpm_pulses_per_rev / rpm_max` | `1 / 65000` | Impulse je Umdrehung und Alarmdrehzahl. |
| `rpm_input` | `digital` | Eingang `digital` oder `analog`. |
| `temp_sensor` | `none` | `none`, `ds18b20`, `ntc` oder `mlx90614`. |
| `temp_warn_c / temp_critical_c / temp_hysteresis_c` | `55 / 70 / 3` | Warnung, kritisch, Hysterese, °C. |
| `protect_output / protect_latch` | `on / off` | Schutzausgang und ob er bis zur Quittierung offen bleibt. |
| `light_level / light_max_level / light_auto_off_s` | `60 / 80 / 600` | Startstufe, Obergrenze, Abschaltzeit. |
| `allow_unsigned_upload` | `off` | Unsigniertes Abbild annehmen (nur Werkbank). |
| `server_update_enabled` | `off` | Ein von EH3D-SERVER gesendetes Update annehmen. |
| `server_update_key` | - | Schlüssel, den EH3D-SERVER für diesen Knoten erzeugt hat, 64 Hex-Zeichen; nur schreibbar. |
| `aux_token_in_query` | `off` | Zugriffstoken in der Adresse annehmen (`?token=`). |

## Sicherheit und Stoppverhalten

- Der Schutzausgang ist beim Start und bei stehendem Knoten Low; Stromausfall oder Absturz öffnet die Stoppleitung.
- Er öffnet bei Überdrehzahl, kritischer Temperatur oder stummem, aktiviertem Temperatursensor. Mit `protect_latch` bleibt er bis zur Quittierung offen.
- Bei `temp_sensor = none` oder ohne Drehzahlsensor werden diese Ursachen nicht überwacht.
- Die Kalibrierung ändert alle Messwerte und ist aus, bis ein Administrator sie erlaubt.
- Die Kamera nutzt standardmäßig Digest; Fehlanmeldungen werden gebremst.
- **Der Schutzausgang ist eine Hilfe, keine Sicherheitsfunktion.** Den Hardware-Stopp der Maschine unverändert lassen.

## Fehlercodes

Codes der Selbstprüfung (in `selfcheck_codes`; das Urteil ist `ok`, `warn` oder `fail`):

| Code | Schwere | Bedeutung |
|---|---|---|
| `AUX-C01` | fail | Kamera an, aber nicht gestartet. |
| `AUX-L01` | info | Seit Start kein Laserwert. |
| `AUX-L02` | fail | Laserfehler. |
| `AUX-L03` | warn | Letzter Wert zu alt. |
| `AUX-L04` | warn | Schwaches Signal oder große Streuung. |
| `AUX-L05` | info | Kalibrierung erlaubt. |
| `AUX-R01` | warn | Verrauschte Drehzahlimpulse. |
| `AUX-R02` | fail | Über `rpm_max`. |
| `AUX-R03` | fail | Seit länger als `rpm_start_ms` Lauf befohlen und 0 U/min. Braucht den Laufeingang (`spindle_run_gpio`); mit `rpm_require_pulses` öffnet auch der Schutzausgang (`no_pulses`) und bleibt offen, bis der Befehl zurückgenommen wird. |
| `AUX-R04` | fail | Drehzahlmessung eingeschaltet ohne Pin. |
| `AUX-T01` | fail | Temperatursensor liefert nichts. |
| `AUX-T02` | warn | Spindel warm. |
| `AUX-T03` | fail | Spindel heiß. |
| `AUX-T04` | warn | Mehrere Sensoren, keiner gewählt (`temp_rom`). |
| `AUX-P01` | warn | Schutzausgang abgeschaltet. |
| `AUX-P02` | warn | Schutzausgang offen. |
| `AUX-P03` | fail | Schutzausgang eingeschaltet ohne Pin. |
| `AUX-S01` | warn | LED-Ring nicht gefunden. |
| `AUX-S02` | warn | Kein Token. |
| `AUX-S03` | info | RTSP/ONVIF an ohne Passwort. |
| `AUX-U01` | warn | Unsignierte Uploads werden angenommen (Werkbank-Einstellung). |

Antworten der Anfragen:

| Code | Bedeutung |
|---|---|
| `too_few / too_noisy / out_of_range / no_readings` | Messung unbrauchbar (`why`). |
| `too_fast / hot / sensor_silent / no_pulses` | Warum der Schutzausgang offen ist. |
| `409 still_active` | Ursache besteht noch. |
| `400 bad_request + key` | Ein Wort passt nicht. |
| `503 no camera / no picture / no_light` | Kamera oder Ring fehlt. |

Ablehnungen der Web-Oberfläche:

| Code | Bedeutung |
|---|---|
| `403 outside_network` | Die Anfrage kommt aus einem nicht erlaubten Netz. |
| `403 forbidden` | Ihre Rolle darf das nicht. |
| `429 too_many_attempts` | Zu viele falsche Passwörter; `wait_s` Sekunden warten. |
| `403 password_again` | Diese Aktion verlangt das Passwort erneut. |
| `403 wrong_password` | Das erneut eingegebene Passwort ist falsch. |
| `invalid` | Eine Einstellung ist falsch; `problems` nennt jedes Feld. |
| `422 would_lock_out` | Die neue Liste erlaubter Netze würde Sie aussperren. |
| `409 not_newer` | Das Abbild ist nicht neuer als das laufende. |
| `wrong_firmware` | Das Abbild gehört zu einer anderen Platine oder nennt keine Platine (altes Abbild). |

## Fehlersuche

| Symptom | Was prüfen oder tun |
|---|---|
| `AUX-C01` oder kein Bild. | Kamerapins in menuconfig, Modell und PSRAM prüfen. |
| Laser misst nie. | I2C-Pins setzen (ab Werk ungesetzt), Versorgung und `laser_enabled` prüfen. |
| Schutzausgang bleibt offen. | `protect_reason` und `protect_latched` lesen; Ursache beseitigen, dann quittieren. |
| RTSP weist den Player ab. | `stream_password` setzen; der Player muss Digest nutzen; `admin_sources` prüfen. |
| Messungen als `too_noisy` abgelehnt. | Sensor reinigen, ebenes mattes Ziel, Montage prüfen. |
| 403 oder 429 bei Programmen. | Quelle außerhalb `admin_sources` oder gebremst: warten. |

## Grenzen

- Ein Laserpunkt: Neigung braucht mehrere Messungen.
- Der Knoten nimmt kein Video auf.
- Der Knoten öffnet nur die Stoppleitung; die Steuerung stoppt die Maschine.
- Nur vertrauenswürdiges Werkstattnetz.

## Nicht an Hardware erprobt

Kamera, Laser, Temperatur- und Drehzahlsensor, LED-Ring, Schutzausgang, Ethernet, WLAN, Oberfläche und Update: nichts lief auf einer Platine. Die Oberfläche wurde im Browser gegen einen nachgebildeten Knoten geübt.

Auf der ersten Platine HARDWARE_CHECKLIST.md befolgen.
