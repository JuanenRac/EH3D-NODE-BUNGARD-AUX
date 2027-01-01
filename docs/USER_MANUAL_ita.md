# EH3D-NODE-BUNGARD-AUX: manuale utente

[English](USER_MANUAL.md) · [Español](USER_MANUAL_spa.md) · [Deutsch](USER_MANUAL_deu.md) · [Français](USER_MANUAL_fra.md) · **Italiano** · [日本語](USER_MANUAL_jpn.md) · [中文](USER_MANUAL_zho.md) · [Português](USER_MANUAL_por.md)

**[Guida al cablaggio e alla programmazione](WIRING_AND_FLASHING_ita.md)**

Firmware per un ESP32-S3 montato sulla testa di un trapano Bungard CCD: misura l'altezza del piano con un sensore di distanza laser, mostra il lavoro con una telecamera (MJPEG, RTSP, ONVIF) e un anello di LED, legge velocità e temperatura del mandrino e apre un'uscita di protezione quando il mandrino non deve girare.

Stato: regole provate al computer, il firmware si compila. **Mai scritto o eseguito su una scheda; nessuna misura mai fatta.**

## Cablaggio

**Tutti i pin e i collegamenti seguenti sono quelli definiti dal codice. Nessuno è stato verificato su una scheda reale: considerarli non confermati e controllarli con lo schema della scheda e un multimetro.**

I valori di telecamera e W5500 sono quelli della Waveshare ESP32-S3-ETH. Tutti i pin di sensori e uscite valgono `-1` (non cablati) finché non li si imposta nel pannello (pagina della testa, «Pin della testa»); i pin restano nel nodo, sopravvivono a un aggiornamento e valgono dopo un riavvio. Un'immagine compilata da sé può partire dai pin di `idf.py menuconfig` (menu `EH3D Bungard AUX`).

| Parte | Collegamento | Significato |
|---|---|---|
| Rete cablata | W5500 SPI: MOSI 11, MISO 12, SCLK 13, CS 14, INT 10, RST 9 | Solo su `s3-eth`; `s3-wifi` usa il Wi-Fi. |
| Telecamera | XCLK 3, SDA 48, SCL 47, VSYNC 1, HREF 2, PCLK 39, D0-D7 41 45 46 42 40 38 15 18 | OV2640 o OV5640 (i formati grandi richiedono PSRAM). |
| Laser | I2C: AUX_I2C_SDA, AUX_I2C_SCL = -1 | VL53L1X. Su quella scheda la telecamera usa GPIO 41 e 42, quindi i pin I2C non sono impostati. |
| Sensore di velocità | AUX_RPM_GPIO / AUX_RPM_ANALOG_GPIO = -1 | Sensore Hall o disco forato. |
| Temperatura | AUX_ONEWIRE_GPIO / AUX_NTC_GPIO / I2C = -1 | DS18B20, partitore NTC o MLX90614. |
| Uscita di protezione | AUX_PROTECT_GPIO = -1 | Alta solo se il mandrino può girare. Collegare alla linea di arresto con relè o optoisolatore aperto senza alimentazione. |
| Anello di LED | AUX_LIGHT_GPIO = -1 | Otto WS2812 su un filo dati. |

## Prima configurazione

1. Prendere l'immagine della scheda (`s3-eth` o `s3-wifi`) dalla release o compilarla con ESP-IDF 5.5.5. `-complete.bin` si scrive all'indirizzo 0 via cavo; `-app.bin` è quella accettata dal pannello. Nessuna immagine è ancora stata scritta su una scheda.
2. Se si compila l'immagine, impostare prima i pin della scheda in menuconfig.
3. Nella pagina Testa impostare il token (da 8 a 64 caratteri), `stream_password` per la telecamera e i sensori montati.
4. Un nodo senza utenti apre la rete Wi-Fi `EH3D-SETUP-xxxxxx`. La sua password è il codice di configurazione, mostrato solo sulla console USB (ripetuto ogni 15 s).
5. Collegarsi, aprire `http://192.168.4.1/`, inserire il codice e creare l'amministratore.
6. Impostare il collegamento (cavo o Wi-Fi a cui unirsi) e il nome del nodo.

Tenere premuto BOOT per 8 s entro i primi 30 s dall'accensione cancella impostazioni e utenti.

## Pannello web

HTTP sulla porta 80 e HTTPS sulla 443 con un certificato generato dal nodo (modo `http`, `both` o `https`; predefinito `both`). Otto lingue. Ruoli: amministratore (tutto) e lettore (solo lettura). Le password errate vengono rallentate e le richieste da reti non consentite (`admin_sources`) rifiutate. Nel modo `https` l'HTTP in chiaro reindirizza soltanto: nessuna rotta che chiede un token o una chiave vi risponde, e se il server HTTPS non può avviarsi il pannello resta in HTTP per essere riparato mentre le rotte dei programmi restano chiuse. Un programma che parla solo HTTP, EH3D-SERVER compreso, non può più leggere lo stato né le misure. ONVIF e la foto sono annunciati come `https://` con il certificato del nodo, che molti lettori rifiutano. Per questi usa `both`. Il video RTSP non è HTTP e non cambia. La modalità web e `admin_sources` non hanno un campo nel pannello: si cambiano solo tramite l'API.

| Pagina | Significato |
|---|---|
| Summary / Overview | Stato in tempo reale di telecamera, laser, velocità, temperatura, protezione e autodiagnosi. |
| Head | Tutte le impostazioni di telecamera, video, laser, mandrino, luce e protezione; misurare, calibrare il laser, riconoscere la protezione. |
| Network / Wi-Fi | Ethernet o Wi-Fi, DHCP o indirizzo fisso, nome host, punto di accesso, reti di riserva. |
| Users | Creare, modificare ed eliminare utenti e ruoli; cambiare la propria password (da 8 a 64 caratteri). |
| Firmware / Update | I due slot del firmware; caricare un'immagine, installare dalla release di GitHub, cambiare o copiare slot. |
| Log | Il registro del nodo. |
| System | Riavvio, ripristino di fabbrica, riavvio periodico, fuso orario e NTP, esportazione e importazione delle impostazioni (l'esportazione contiene segreti: tenerla privata). Ogni riavvio chiesto da una persona (riavvio, ripristino di fabbrica, altro slot, caricamento di un firmware o installazione da GitHub) è rifiutato mentre il mandrino gira o l'uscita di protezione è trattenuta; il riavvio periodico aspetta. |
| Help / About | Un argomento di aiuto per ogni pagina. |

**Alcune azioni richiedono di nuovo la password.** La sola sessione aperta non basta per: creare un utente, cambiare qualsiasi password (anche la propria), rendere qualcuno amministratore, ripristinare il nodo alle impostazioni di fabbrica o modificare `protect_output`, `protect_latch`, `temp_sensor`, `temp_rom`, `temp_critical_c`, `temp_stale_ms`, `temp_warn_c`, `temp_hysteresis_c`, `ntc_*`, `rpm_enabled`, `rpm_max`, `rpm_pulses_per_rev`, `rpm_stale_ms`, `rpm_hysteresis`, `rpm_require_pulses`, `rpm_start_ms`, `spindle_run_*`, `rpm_input`, `rpm_edge`, `rpm_auto_threshold`, `rpm_threshold_*`, `stream_brake_*`, o l'attivazione di `stream_allow_plain`, `laser_calibration_enabled` o `allow_unsigned_upload`. Il nodo chiede la password della persona che ha effettuato l'accesso e la verifica da sé (`password_again` nel corpo della richiesta; `current` quando si cambia la propria password). Le password errate contano nello stesso limite dell'accesso, e la password non viene mai salvata né registrata. Viene richiesta anche per esportare le impostazioni (il file contiene i segreti; `POST /api/v1/config/export`), eliminare un utente, cambiare il token di accesso (`token`, `stream_user`, `stream_password`) e cambiare un'impostazione di rete (`uplink`, `ip.*`, `ap.*`, `sta.*`, `node.id`, `node.hostname`, `web.*`, `address`, `port`, `rtsp_port`, `rtsp_enabled`, `onvif_enabled`). Le altre impostazioni si salvano come prima, così come togliere un diritto. È richiesta anche per attivare `server_update_enabled` o `aux_token_in_query` e per cambiare `server_update_key`.

## Interfacce

`/api/status` risponde sempre. Le altre richiedono il token come `Authorization: Bearer` (`?token=` viene letto solo con `aux_token_in_query` attivo, disattivato di fabbrica: un indirizzo può finire nei registri). Dettagli in CONTRACT.md.

**Aggiornamento inviato da EH3D-SERVER** (disattivato di fabbrica): `GET /api/v1/server-update` e `POST /api/v1/server-update/image`, senza accesso. Ogni richiesta porta una prova fatta con la chiave di questo nodo e un nonce monouso. L'immagine viene installata solo con la firma delle release, per questa scheda e più nuova, e viene rifiutata mentre il mandrino gira o l'uscita di protezione è trattenuta. Nel modo `https` queste due rotte rispondono solo in HTTPS: registra il nodo in EH3D-SERVER con lo schema `https` e conferma l'impronta del suo certificato. Provato solo su un computer.

| Richiesta | Significato |
|---|---|
| `GET /api/status` | Tutte le letture e l'autodiagnosi. |
| `POST /api/measure?samples=N` | Altezza del piano: mediana di più letture. |
| `GET /stream` | MJPEG finché il visore chiude. |
| `GET /api/snapshot` | Un JPEG. |
| `GET\|POST /api/light` | Stato o modifica dell'anello (`on`, `level`, `tone`, `color`, `sectors`, `cue`, `cue_ms`). |
| `POST /api/laser/calibrate?kind=offset\|xtalk\|reset&mm=N` | Calibrare il laser su un bersaglio piano (da 10 a 4000 mm); solo se consentito. |
| `POST /api/protect/ack` | Liberare una protezione trattenuta. |
| `rtsp://ADDRESS:554/stream1 + ONVIF` | Accesso telecamera con `stream_user` e `stream_password`; senza password non si serve nulla. |

API del pannello (utente autenticato):

```text
GET  /api/v1/session status wifi/scan config head head/status users log ota/progress ota/copy ota/check
POST /api/v1/setup login logout users config/export reboot factory-reset time head/measure head/laser/calibrate head/protect/ack ota ota/signature ota/switch ota/copy ota/install ota/check
PUT  /api/v1/config head account
```

## Impostazioni

Si modificano nel pannello; le chiavi sono quelle di `head.cfg.example`, che le elenca tutte.

| Chiave | Predefinito | Significato |
|---|---|---|
| `name` | `bungard-aux` | Nome del nodo. |
| `address` | — | Salvato ma non applicato: l'indirizzo si imposta nella pagina Rete (`ip.*`). |
| `port` | `80` | Salvata ma non applicata: il pannello e ONVIF rispondono sulla porta 80 (443 per HTTPS). |
| `token` | — | Token per misurare e vedere la telecamera. |
| `camera_enabled / camera_model` | `on / auto` | Telecamera attiva e modello. |
| `camera_width x camera_height` | `640 x 480` | Formato massimo voluto. |
| `rtsp_enabled / rtsp_port / onvif_enabled` | `on / 554 / on` | Server video. |
| `stream_user / stream_password` | `viewer / —` | Accesso telecamera. |
| `stream_allow_plain` | `off` | Consentire Basic e password in chiaro. |
| `stream_brake_tries` | `5` | Accessi errati prima del blocco. |
| `laser_samples / laser_offset_mm` | `7 / 0` | Letture per misura e scostamento sopra la punta. |
| `laser_range_min_mm - laser_range_max_mm` | `20 - 400` | Distanza affidabile, mm. |
| `laser_sigma_max_mm` | `0.15` | Dispersione massima accettata, mm. Il sensore del nodo dà millimetri interi: una dispersione fino a 1 mm è sempre accettata e non se ne riporta mai una inferiore a 0,29 mm. |
| `laser_calibration_enabled` | `off` | Consentire la calibrazione. |
| `rpm_pulses_per_rev / rpm_max` | `1 / 65000` | Impulsi per giro e velocità di allarme. |
| `rpm_input` | `digital` | Ingresso `digital` o `analog`. |
| `temp_sensor` | `none` | `none`, `ds18b20`, `ntc` o `mlx90614`. |
| `temp_warn_c / temp_critical_c / temp_hysteresis_c` | `55 / 70 / 3` | Avviso, critico, isteresi, °C. |
| `protect_output / protect_latch` | `on / off` | Uscita di protezione e se resta aperta fino al riconoscimento. |
| `light_level / light_max_level / light_auto_off_s` | `60 / 80 / 600` | Livello iniziale, massimo, spegnimento. |
| `allow_unsigned_upload` | `off` | Accettare immagine senza firma (solo banco). |
| `server_update_enabled` | `off` | Accettare un aggiornamento inviato da EH3D-SERVER. |
| `server_update_key` | - | Chiave che EH3D-SERVER ha creato per questo nodo, 64 caratteri esadecimali; sola scrittura. |
| `aux_token_in_query` | `off` | Accettare il token di accesso nell'indirizzo (`?token=`). |

## Sicurezza e comportamento all'arresto

- L'uscita di protezione è bassa all'avvio e ogni volta che il nodo non funziona; un blackout o un crash apre la linea di arresto.
- Si apre per sovravelocità, temperatura critica o sensore di temperatura attivo ma muto. Con `protect_latch` resta aperta fino al riconoscimento.
- Con `temp_sensor = none` o senza sensore di velocità, quelle cause non sono sorvegliate.
- La calibrazione cambia tutte le letture ed è spenta finché un amministratore la consente.
- La telecamera usa Digest di fabbrica; gli accessi errati sono frenati.
- **L'uscita di protezione è un aiuto, non una funzione di sicurezza.** Lasciare com'è l'arresto fisico della macchina.

## Codici di errore

Codici di autodiagnosi (in `selfcheck_codes`; il verdetto è `ok`, `warn` o `fail`):

| Codice | Gravità | Significato |
|---|---|---|
| `AUX-C01` | fail | Telecamera attiva ma non avviata. |
| `AUX-L01` | info | Nessuna lettura laser dall'avvio. |
| `AUX-L02` | fail | Guasto del laser. |
| `AUX-L03` | warn | Ultima lettura troppo vecchia. |
| `AUX-L04` | warn | Segnale debole o molta dispersione. |
| `AUX-L05` | info | Calibrazione consentita. |
| `AUX-R01` | warn | Impulsi disturbati. |
| `AUX-R02` | fail | Sopra `rpm_max`. |
| `AUX-R03` | fail | Comandato a girare da più di `rpm_start_ms` e legge 0 giri. Serve l'ingresso marcia (`spindle_run_gpio`); con `rpm_require_pulses` si apre anche la protezione (`no_pulses`) e resta aperta finché il comando non viene tolto. |
| `AUX-R04` | fail | Misura di velocità attiva senza pin. |
| `AUX-T01` | fail | Il sensore di temperatura non legge. |
| `AUX-T02` | warn | Mandrino tiepido. |
| `AUX-T03` | fail | Mandrino caldo. |
| `AUX-T04` | warn | Più sensori e nessuno scelto (`temp_rom`). |
| `AUX-P01` | warn | Uscita di protezione disattivata. |
| `AUX-P02` | warn | Uscita di protezione aperta. |
| `AUX-P03` | fail | Uscita di protezione attiva senza pin. |
| `AUX-S01` | warn | Anello LED non trovato. |
| `AUX-S02` | warn | Nessun token. |
| `AUX-S03` | info | RTSP/ONVIF attivi senza password. |
| `AUX-U01` | warn | Caricamenti senza firma accettati (impostazione da banco). |

Risposte delle richieste:

| Codice | Significato |
|---|---|
| `too_few / too_noisy / out_of_range / no_readings` | Misura non utilizzabile (`why`). |
| `too_fast / hot / sensor_silent / no_pulses` | Perché la protezione è aperta. |
| `409 still_active` | La causa c'è ancora. |
| `400 bad_request + key` | Una parola non va bene. |
| `503 no camera / no picture / no_light` | Manca la telecamera o l'anello. |

Rifiuti del pannello web:

| Codice | Significato |
|---|---|
| `403 outside_network` | La richiesta viene da una rete non consentita. |
| `403 forbidden` | Il ruolo non lo permette. |
| `429 too_many_attempts` | Troppe password errate; attendere `wait_s` secondi. |
| `403 password_again` | Questa azione richiede di nuovo la password. |
| `403 wrong_password` | La password reinserita è errata. |
| `invalid` | Un'impostazione è errata; `problems` indica ogni campo. |
| `422 would_lock_out` | Il nuovo elenco di reti consentite vi escluderebbe. |
| `409 not_newer` | L'immagine non è più recente di quella in esecuzione. |
| `wrong_firmware` | L'immagine è per un'altra scheda, o non indica la scheda (immagine vecchia). |

## Risoluzione dei problemi

| Sintomo | Cosa controllare o fare |
|---|---|
| `AUX-C01` o nessuna immagine. | Controllare i pin telecamera in menuconfig, il modello e la PSRAM. |
| Il laser non legge mai. | Impostare i pin I2C (non impostati di fabbrica), controllare alimentazione e `laser_enabled`. |
| La protezione resta aperta. | Leggere `protect_reason` e `protect_latched`; rimuovere la causa e riconoscere. |
| RTSP rifiuta il lettore. | Impostare `stream_password`; il lettore deve usare Digest; controllare `admin_sources`. |
| Misure rifiutate `too_noisy`. | Pulire il sensore, bersaglio piano e opaco, controllare il montaggio. |
| 403 o 429 ai programmi. | Sorgente fuori da `admin_sources` o frenata: attendere. |

## Limiti

- Un solo punto laser: l'inclinazione richiede più misure.
- Il nodo non registra video.
- Il nodo apre solo la linea di arresto; ferma la macchina l'unità di controllo.
- Solo rete di officina fidata.

## Non provato su hardware

Telecamera, laser, sensori di temperatura e velocità, anello, uscita di protezione, Ethernet, Wi-Fi, pannello e aggiornamento: nulla ha funzionato su una scheda. Il pannello è stato provato nel browser contro un nodo finto.

Sulla prima scheda seguire HARDWARE_CHECKLIST.md.
