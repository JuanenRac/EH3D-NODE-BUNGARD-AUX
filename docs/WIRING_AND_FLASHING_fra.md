# EH3D-NODE-BUNGARD-AUX: guide de câblage et de flashage

[English](WIRING_AND_FLASHING.md) · [Español](WIRING_AND_FLASHING_spa.md) · [Deutsch](WIRING_AND_FLASHING_deu.md) · **Français** · [Italiano](WIRING_AND_FLASHING_ita.md) · [日本語](WIRING_AND_FLASHING_jpn.md) · [中文](WIRING_AND_FLASHING_zho.md) · [Português](WIRING_AND_FLASHING_por.md)

[Manuel d'utilisation](USER_MANUAL_fra.md)

> **Rien de ce qui est décrit ici n'a été essayé sur une carte, un module ou une machine.** Tout vient du code source, de ses réglages et des fichiers publiés. Vérifiez chaque broche avec le schéma de votre carte et un multimètre, retirez l'outil et gardez une main sur l'interrupteur général. Rien de cela n'est un système de sécurité.

*Traduction non relue par un locuteur natif ; la page anglaise fait référence.*

Ce nœud est monté sur la tête de perçage : caméra, capteur laser de distance, vitesse et température de la broche, sortie de protection.

## 1. Ce qu'il faut

- Une carte ESP32-S3 : **s3-eth** (Waveshare ESP32-S3-ETH, W5500, câble) ou **s3-wifi** (ESP32-S3-WROOM-1 N16R8, Wi-Fi seul). 16 Mo de flash et PSRAM octale. Une image ne vaut que pour une carte.
- Un câble USB de données et un ordinateur avec Python.
- Une caméra OV2640 ou OV5640 ; en option un laser VL53L1X, un capteur de vitesse de broche, un capteur de température, un anneau de huit LED WS2812 et un relais ou optocoupleur pour la sortie de protection.

## 2. Carte et alimentation

Alimentez la carte par USB-C ou sa broche 5 V ; la carte Ethernet accepte aussi le PoE si elle a la partie PoE. Jamais PoE et 5 V en même temps.

Les broches caméra et W5500 de la compilation sont celles de la Waveshare ESP32-S3-ETH. L'image `s3-wifi` utilise les mêmes broches caméra : sur cette carte, câblez-les vous-même et vérifiez chacune (GPIO 48 pilote aussi sa LED).

## 3. Câblage : entrées et sorties

**Les images publiées n'ont aucune broche pour le laser, le capteur de vitesse, le capteur de température, la sortie de protection ni l'anneau de LED (toutes à `-1`).** Avec elles, seuls le réseau, le panneau et la caméra peuvent fonctionner. Pour le reste, compilez depuis les sources et définissez les broches (voir Flashage).

| Élément | GPIO |
|---|---|
| W5500 (s3-eth) | MOSI 11, MISO 12, SCLK 13, CS 14, INT 10, RST 9 |
| Caméra | XCLK 3, SIOD 48, SIOC 47, VSYNC 1, HREF 2, PCLK 39, D0-D7 41 45 46 42 40 38 15 18 |

| Élément | Réglage de compilation (tous -1) | Remarques |
|---|---|---|
| Laser (VL53L1X) | AUX_I2C_SDA, AUX_I2C_SCL | 3.3 V |
| Capteur de vitesse de broche | AUX_RPM_GPIO / AUX_RPM_ANALOG_GPIO | 3.3 V; ADC1: GPIO 1-10 |
| DS18B20 | AUX_ONEWIRE_GPIO | 4.7 kΩ → 3.3 V |
| NTC | AUX_NTC_GPIO | ADC |
| MLX90614 | AUX_I2C_SDA, AUX_I2C_SCL | I2C |
| Sortie de protection | AUX_PROTECT_GPIO | haut = rotation permise ; relais ou optocoupleur |
| Anneau de LED | AUX_LIGHT_GPIO | 5 V, 330 Ω, 470 µF |

## 4. Arrêt physique

- **Ce nœud n'a pas d'entrée d'arrêt.** L'arrêt matériel de la machine reste tel quel.
- La sortie de protection n'est à l'état haut que tant que la broche peut tourner, et à l'état bas au démarrage et dès que le nœud ne fonctionne pas. Insérez-la dans la ligne d'arrêt par un relais ou optocoupleur qui s'ouvre seul sans courant.
- C'est une aide, pas une fonction de sécurité.

## 5. Flashage

Les commandes ci-dessous utilisent le fichier `s3-eth`. Pour la carte Wi-Fi, remplacez `s3-eth` par `s3-wifi`.

Téléchargez `eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin` et `eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin.sha256` dans un même dossier depuis la [dernière release](https://github.com/JuanenRac/EH3D-NODE-BUNGARD-AUX/releases/latest) (0.2.0 à la rédaction ; prenez les noms les plus récents).

Vérifiez le téléchargement dans PowerShell. Les deux valeurs doivent être égales ; sinon, n'utilisez pas le fichier.

```powershell
(Get-FileHash .\eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin -Algorithm SHA256).Hash.ToLower()
Get-Content .\eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin.sha256
```

Installez esptool, branchez la carte avec un câble USB de données et trouvez son port dans le Gestionnaire de périphériques (`COM5` est un exemple). Si le port n'apparaît pas, maintenez BOOT, appuyez sur RESET puis relâchez BOOT. `flash_id` doit répondre avant toute écriture.

```powershell
py -m pip install esptool
py -m esptool --chip esp32s3 -p COM5 flash_id
py -m esptool --chip esp32s3 -p COM5 write_flash 0x0 eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin
```

Le fichier `-complete.bin` s'écrit à l'adresse `0x0` et **écrase les réglages et utilisateurs enregistrés**. `-app.bin` sert uniquement à la page Firmware du panneau, une fois le nœud en marche.

Les fichiers `.sig` sont les signatures que le firmware vérifie dans ses propres mises à jour ; le flashage par câble ne les vérifie pas, contrôlez donc le SHA-256.

Pour utiliser capteurs et sorties, compilez avec ESP-IDF 5.5.5 dans une copie du dépôt, définissez les broches dans le menu `EH3D Bungard AUX` et flashez (cela remplace l'image publiée) :

```powershell
idf.py -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.board.s3-eth" set-target esp32s3
idf.py menuconfig
idf.py -p COM5 build flash
```

### Images sans marque de carte et récupération par câble

À partir de la version qui suit la 0.1.8, le nœud refuse toute image de firmware qui n'indique pas sa carte (`wrong_firmware`) : un fichier envoyé depuis le panneau, une version de GitHub, une image envoyée par EH3D-SERVER et le démarrage de l'autre emplacement. **Les images déjà publiées (jusqu'à la 0.1.8) n'ont pas de marque et sont refusées** : un nœud avec le nouveau firmware ne peut donc pas y revenir depuis le panneau. Un nœud avec un firmware plus ancien se met à jour vers le nouveau comme d'habitude.

Pour remettre une ancienne image, ou récupérer un nœud qui ne peut pas être mis à jour par le réseau, utilisez le câble : écrivez le `-complete.bin` de votre carte avec les commandes ci-dessus (`write_flash 0x0`). Le câble ne vérifie pas la marque. Les réglages et utilisateurs enregistrés sont écrasés : exportez d'abord les réglages si le nœud répond encore. Non essayé sur une carte.

## 6. Premier démarrage

Le journal et le code de configuration sortent sur le **port USB natif** de la puce (GPIO 19/20), à 115200 bauds, dans tout moniteur série. Sur une carte à deux prises USB, prenez la native, pas celle du pont USB-série.

1. Ouvrez le moniteur série et réinitialisez la carte. Tant qu'il n'y a pas d'utilisateur, le code est affiché toutes les 15 secondes.
2. Rejoignez le réseau Wi-Fi `EH3D-SETUP-xxxxxx` ; son mot de passe est ce code.
3. Ouvrez `http://192.168.4.1/`, saisissez le code et créez l'administrateur.
4. Choisissez l'accès (câble ou le Wi-Fi à rejoindre) et le nom du nœud.
5. Sur la page Tête, définissez le jeton d'accès (8 à 64 caractères), le `stream_password` de la caméra et les capteurs montés.

Maintenir BOOT 8 secondes dans les 30 premières secondes après la mise sous tension efface réglages et utilisateurs.

## 7. Comment vérifier

- Le journal série affiche `EH3D-NODE-BUNGARD-AUX` et la version.
- `http://ADRESSE/api/status` répond sans jeton : mesures et verdict de l'autotest avec ses codes.
- `/stream` montre la caméra (avec le jeton) ; RTSP et ONVIF seulement après avoir défini `stream_password`.
- Sortie de protection câblée : vérifiez au multimètre qu'elle est basse quand le nœud est éteint.
- Autotest en lecture seule depuis un ordinateur :

```powershell
python tools/selftest.py --host NODE --token TOKEN --user admin --password PASS
```

## 8. Ce qui n'est pas connu

- Les broches des capteurs et sorties sur une carte réelle : aucune n'est choisie.
- Aucun pilote de capteur n'a tourné et aucune mesure n'a jamais été prise.
- Le montage sur la tête et le courant nécessaire à la caméra et aux LED.
