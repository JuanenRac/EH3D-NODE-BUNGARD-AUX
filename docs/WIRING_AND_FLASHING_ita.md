# EH3D-NODE-BUNGARD-AUX: guida al cablaggio e alla programmazione

[English](WIRING_AND_FLASHING.md) · [Español](WIRING_AND_FLASHING_spa.md) · [Deutsch](WIRING_AND_FLASHING_deu.md) · [Français](WIRING_AND_FLASHING_fra.md) · **Italiano** · [日本語](WIRING_AND_FLASHING_jpn.md) · [中文](WIRING_AND_FLASHING_zho.md) · [Português](WIRING_AND_FLASHING_por.md)

[Manuale utente](USER_MANUAL_ita.md)

> **Nulla di quanto descritto qui è stato provato su una scheda, un modulo o una macchina.** Tutto viene dal codice sorgente, dalle sue impostazioni e dai file pubblicati. Verificare ogni pin con lo schema della scheda e con un multimetro, togliere l'utensile e tenere una mano sull'interruttore generale. Niente di questo è un sistema di sicurezza.

*Traduzione non rivista da un madrelingua; fa fede la pagina inglese.*

Questo nodo sta sulla testa di foratura: telecamera, sensore laser di distanza, velocità e temperatura del mandrino, uscita di protezione.

## 1. Cosa serve

- Una scheda ESP32-S3: **s3-eth** (Waveshare ESP32-S3-ETH, W5500, cavo) o **s3-wifi** (ESP32-S3-WROOM-1 N16R8, solo Wi-Fi). 16 MB di flash e PSRAM octal. Ogni immagine vale per una sola scheda.
- Un cavo USB dati e un computer con Python.
- Una telecamera OV2640 o OV5640; facoltativi laser VL53L1X, sensore di velocità del mandrino, sensore di temperatura, anello di otto LED WS2812 e un relè o optoisolatore per l'uscita di protezione.

## 2. Scheda e alimentazione

Alimentare la scheda via USB-C o dal pin 5 V; la scheda Ethernet accetta anche il PoE se ha la parte PoE. Mai PoE e 5 V insieme.

I pin di telecamera e W5500 della build sono quelli della Waveshare ESP32-S3-ETH. L'immagine `s3-wifi` usa gli stessi pin di telecamera: su quella scheda vanno cablati a mano e verificati uno per uno (il GPIO 48 comanda anche il suo LED).

## 3. Cablaggio: ingressi e uscite

**Le immagini pubblicate non hanno pin per laser, sensore di velocità, sensore di temperatura, uscita di protezione né anello LED (tutti `-1`).** Con esse possono funzionare solo rete, pannello e telecamera. Per il resto compilare dai sorgenti e impostare i pin (vedi Programmazione).

| Parte | GPIO |
|---|---|
| W5500 (s3-eth) | MOSI 11, MISO 12, SCLK 13, CS 14, INT 10, RST 9 |
| Telecamera | XCLK 3, SIOD 48, SIOC 47, VSYNC 1, HREF 2, PCLK 39, D0-D7 41 45 46 42 40 38 15 18 |

| Parte | Impostazione di build (tutte -1) | Note |
|---|---|---|
| Laser (VL53L1X) | AUX_I2C_SDA, AUX_I2C_SCL | 3.3 V |
| Sensore di velocità del mandrino | AUX_RPM_GPIO / AUX_RPM_ANALOG_GPIO | 3.3 V; ADC1: GPIO 1-10 |
| DS18B20 | AUX_ONEWIRE_GPIO | 4.7 kΩ → 3.3 V |
| NTC | AUX_NTC_GPIO | ADC |
| MLX90614 | AUX_I2C_SDA, AUX_I2C_SCL | I2C |
| Uscita di protezione | AUX_PROTECT_GPIO | alto = può girare; relè o optoisolatore |
| Anello LED | AUX_LIGHT_GPIO | 5 V, 330 Ω, 470 µF |

## 4. Arresto fisico

- **Questo nodo non ha ingresso di arresto.** L'arresto hardware della macchina resta com'è.
- L'uscita di protezione è alta solo mentre il mandrino può girare, e bassa all'avvio e quando il nodo non funziona. Inserirla nella linea di arresto con un relè o optoisolatore che si apra da solo senza corrente.
- È un aiuto, non una funzione di sicurezza.

## 5. Programmazione del firmware

I comandi seguenti usano il file `s3-eth`. Per la scheda Wi-Fi sostituire `s3-eth` con `s3-wifi`.

Scaricare `eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin` e `eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin.sha256` nella stessa cartella dall'[ultima release](https://github.com/JuanenRac/EH3D-NODE-BUNGARD-AUX/releases/latest) (0.2.0 al momento della stesura; usare i nomi più recenti).

Verificare il download in PowerShell. I due valori devono essere uguali; altrimenti non usare il file.

```powershell
(Get-FileHash .\eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin -Algorithm SHA256).Hash.ToLower()
Get-Content .\eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin.sha256
```

Installare esptool, collegare la scheda con un cavo USB dati e trovare la porta in Gestione dispositivi (`COM5` è un esempio). Se la porta non compare, tenere BOOT, premere RESET e rilasciare BOOT. `flash_id` deve rispondere prima di scrivere.

```powershell
py -m pip install esptool
py -m esptool --chip esp32s3 -p COM5 flash_id
py -m esptool --chip esp32s3 -p COM5 write_flash 0x0 eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin
```

Il file `-complete.bin` va scritto all'indirizzo `0x0` e **sovrascrive impostazioni e utenti salvati**. `-app.bin` serve solo alla pagina Firmware del pannello, con il nodo già in funzione.

I file `.sig` sono le firme che il firmware controlla nei propri aggiornamenti; la programmazione via cavo non le controlla, quindi verificare lo SHA-256.

Per usare sensori e uscite, compilare con ESP-IDF 5.5.5 in una copia del repository, impostare i pin nel menu `EH3D Bungard AUX` e programmare (sostituisce l'immagine pubblicata):

```powershell
idf.py -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.board.s3-eth" set-target esp32s3
idf.py menuconfig
idf.py -p COM5 build flash
```

### Immagini senza marca della scheda e recupero via cavo

Dalla versione successiva alla 0.1.8, il nodo rifiuta ogni immagine firmware che non indica la scheda (`wrong_firmware`): un file inviato dal pannello, una versione da GitHub, un'immagine inviata da EH3D-SERVER e l'avvio dell'altro slot. **Le immagini già pubblicate (fino alla 0.1.8) non hanno la marca e vengono rifiutate**, quindi un nodo con il nuovo firmware non può tornare a quelle dal pannello. Un nodo con un firmware precedente si aggiorna al nuovo come sempre.

Per rimettere un'immagine vecchia, o recuperare un nodo che non si può aggiornare via rete, usa il cavo: scrivi il `-complete.bin` della tua scheda con i comandi qui sopra (`write_flash 0x0`). Il cavo non controlla la marca. Sovrascrive impostazioni e utenti salvati, quindi esporta prima le impostazioni se il nodo risponde ancora. Non provato su una scheda.

## 6. Primo avvio

Il log e il codice di configurazione escono dalla **porta USB nativa** del chip (GPIO 19/20), a 115200 baud, in qualsiasi monitor seriale. Su una scheda con due prese USB usare quella nativa, non quella del ponte USB-seriale.

1. Aprire il monitor seriale e riavviare la scheda. Finché non c'è un utente, il codice viene stampato ogni 15 secondi.
2. Collegarsi alla rete Wi-Fi `EH3D-SETUP-xxxxxx`; la password è quel codice.
3. Aprire `http://192.168.4.1/`, inserire il codice e creare l'amministratore.
4. Scegliere l'accesso (cavo o la Wi-Fi a cui unirsi) e il nome del nodo.
5. Nella pagina Testa impostare il token di accesso (8-64 caratteri), lo `stream_password` della telecamera e i sensori montati.

Tenere BOOT per 8 secondi entro i primi 30 secondi dall'accensione cancella impostazioni e utenti.

## 7. Come verificare

- Il log seriale mostra `EH3D-NODE-BUNGARD-AUX` e la versione.
- `http://INDIRIZZO/api/status` risponde senza token: letture e verdetto dell'autodiagnosi con i codici.
- `/stream` mostra la telecamera (con il token); RTSP e ONVIF solo dopo aver impostato `stream_password`.
- Con l'uscita di protezione cablata: verificare col multimetro che sia bassa a nodo spento.
- Autotest in sola lettura da un computer:

```powershell
python tools/selftest.py --host NODE --token TOKEN --user admin --password PASS
```

## 8. Cosa non si sa

- I pin di sensori e uscite su una scheda reale: non ne è stato scelto alcuno.
- Nessun driver di sensore è mai girato e non è mai stata presa una misura.
- Il montaggio sulla testa e la corrente richiesta da telecamera e LED.
