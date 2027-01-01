# EH3D-NODE-BUNGARD-AUX: manuel d'utilisation

[English](USER_MANUAL.md) · [Español](USER_MANUAL_spa.md) · [Deutsch](USER_MANUAL_deu.md) · **Français** · [Italiano](USER_MANUAL_ita.md) · [日本語](USER_MANUAL_jpn.md) · [中文](USER_MANUAL_zho.md) · [Português](USER_MANUAL_por.md)

**[Guide de câblage et de flashage](WIRING_AND_FLASHING_fra.md)**

Firmware pour un ESP32-S3 monté sur la tête d'une perceuse Bungard CCD : mesure la hauteur de la table avec un capteur de distance laser, montre le travail par une caméra (MJPEG, RTSP, ONVIF) avec anneau de LED, lit vitesse et température de la broche et ouvre une sortie de protection quand la broche ne doit pas tourner.

État : règles testées sur ordinateur, firmware construit. **Jamais écrit ni exécuté sur une carte ; aucune mesure prise.**

## Câblage

**Toutes les broches et liaisons ci-dessous sont celles que définit le code. Aucune n'a été vérifiée sur une carte réelle : les considérer comme non confirmées et les contrôler avec le schéma de la carte et un multimètre.**

Les valeurs de la caméra et du W5500 sont celles de la Waveshare ESP32-S3-ETH. Toutes les broches de capteurs et de sorties valent `-1` (non câblées) tant que vous ne les fixez pas dans le panneau (page de la tête, « Broches de la tête ») ; elles sont gardées dans le nœud, survivent à une mise à jour et s'appliquent après un redémarrage. Une image que vous construisez peut partir des broches de `idf.py menuconfig` (menu `EH3D Bungard AUX`).

| Pièce | Liaison | Signification |
|---|---|---|
| Réseau câblé | W5500 SPI: MOSI 11, MISO 12, SCLK 13, CS 14, INT 10, RST 9 | Sur `s3-eth` seulement ; `s3-wifi` utilise le Wi-Fi. |
| Caméra | XCLK 3, SDA 48, SCL 47, VSYNC 1, HREF 2, PCLK 39, D0-D7 41 45 46 42 40 38 15 18 | OV2640 ou OV5640 (les grandes tailles demandent la PSRAM). |
| Laser | I2C: AUX_I2C_SDA, AUX_I2C_SCL = -1 | VL53L1X. Sur cette carte la caméra prend GPIO 41 et 42, les broches I2C ne sont donc pas définies. |
| Capteur de vitesse | AUX_RPM_GPIO / AUX_RPM_ANALOG_GPIO = -1 | Capteur à effet Hall ou disque fendu. |
| Température | AUX_ONEWIRE_GPIO / AUX_NTC_GPIO / I2C = -1 | DS18B20, pont CTN ou MLX90614. |
| Sortie de protection | AUX_PROTECT_GPIO = -1 | Haute seulement quand la broche peut tourner. À relier à la ligne d'arrêt par un relais ou optocoupleur ouvert sans alimentation. |
| Anneau de LED | AUX_LIGHT_GPIO = -1 | Huit WS2812 sur un fil de données. |

## Première mise en service

1. Prendre l'image de la carte (`s3-eth` ou `s3-wifi`) dans la release ou la construire avec ESP-IDF 5.5.5. `-complete.bin` s'écrit à l'adresse 0 par câble ; `-app.bin` est celle qu'accepte le panneau. Aucune image n'a encore été écrite sur une carte.
2. Si vous construisez l'image, fixer d'abord les broches de la carte dans menuconfig.
3. Page Tête : définir le jeton d'accès (8 à 64 caractères), `stream_password` pour la caméra et les capteurs montés.
4. Un nœud sans utilisateur ouvre le réseau Wi-Fi `EH3D-SETUP-xxxxxx`. Son mot de passe est le code de configuration, affiché seulement sur la console USB (répété toutes les 15 s).
5. S'y connecter, ouvrir `http://192.168.4.1/`, saisir le code et créer l'administrateur.
6. Régler la liaison (câble ou Wi-Fi à rejoindre) et le nom du nœud.

Tenir BOOT 8 s dans les 30 premières secondes après la mise sous tension efface réglages et utilisateurs.

## Panneau web

HTTP sur le port 80 et HTTPS sur le 443 avec un certificat que le nœud fabrique lui-même (mode `http`, `both` ou `https` ; `both` par défaut). Huit langues. Rôles : administrateur (tout) et lecteur (lecture). Les mauvais mots de passe sont freinés et les requêtes de réseaux non autorisés (`admin_sources`) refusées. En mode `https`, le HTTP en clair ne fait que rediriger : aucune route qui demande un jeton ou une clé n'y répond, et si le serveur HTTPS ne peut pas démarrer, le panneau reste en HTTP pour être réparé tandis que les routes des programmes restent fermées. Un programme qui ne parle que HTTP, dont EH3D-SERVER, ne peut plus lire l'état ni les mesures. ONVIF et la photo sont annoncés en `https://` avec le certificat du nœud, que beaucoup de lecteurs refusent. Utilisez `both` pour cela. La vidéo RTSP n'est pas du HTTP et ne change pas. Le mode web et `admin_sources` n'ont pas de champ dans le panneau : ils ne se changent que par l'API.

| Page | Signification |
|---|---|
| Summary / Overview | État en direct de la caméra, du laser, de la vitesse, de la température, de la protection et de l'auto-contrôle. |
| Head | Tous les réglages caméra, vidéo, laser, broche, lumière et protection ; mesurer, étalonner le laser, acquitter la protection. |
| Network / Wi-Fi | Ethernet ou Wi-Fi, DHCP ou adresse fixe, nom d'hôte, point d'accès, réseaux de secours. |
| Users | Créer, modifier, supprimer utilisateurs et rôles ; changer son mot de passe (8 à 64 caractères). |
| Firmware / Update | Les deux emplacements de firmware ; envoyer une image, installer depuis la release GitHub, changer ou copier un emplacement. |
| Log | Le journal du nœud. |
| System | Redémarrage, remise d'usine, redémarrage périodique, fuseau et NTP, export et import des réglages (l'export contient des secrets : à garder privé). Tout redémarrage demandé par une personne (redémarrage, réinitialisation d'usine, autre emplacement, envoi d'un firmware ou installation depuis GitHub) est refusé tant que la broche tourne ou que la sortie de protection est retenue ; le redémarrage périodique attend. |
| Help / About | Une rubrique d'aide par page. |

**Certaines actions redemandent le mot de passe.** Une session ouverte ne suffit pas pour : créer un utilisateur, changer un mot de passe (le sien aussi), nommer un administrateur, réinitialiser le nœud aux réglages d'usine ou modifier `protect_output`, `protect_latch`, `temp_sensor`, `temp_rom`, `temp_critical_c`, `temp_stale_ms`, `temp_warn_c`, `temp_hysteresis_c`, `ntc_*`, `rpm_enabled`, `rpm_max`, `rpm_pulses_per_rev`, `rpm_stale_ms`, `rpm_hysteresis`, `rpm_require_pulses`, `rpm_start_ms`, `spindle_run_*`, `rpm_input`, `rpm_edge`, `rpm_auto_threshold`, `rpm_threshold_*`, `stream_brake_*`, ou l'activation de `stream_allow_plain`, `laser_calibration_enabled` ou `allow_unsigned_upload`. Le nœud demande le mot de passe de la personne connectée et le vérifie lui-même (`password_again` dans le corps de la requête ; `current` pour changer son propre mot de passe). Les mots de passe erronés comptent dans la même limite que la connexion, et le mot de passe n'est jamais enregistré ni journalisé. Il est aussi demandé pour exporter les réglages (le fichier contient les secrets ; `POST /api/v1/config/export`), supprimer un utilisateur, changer le jeton d'accès (`token`, `stream_user`, `stream_password`) et changer un réglage réseau (`uplink`, `ip.*`, `ap.*`, `sta.*`, `node.id`, `node.hostname`, `web.*`, `address`, `port`, `rtsp_port`, `rtsp_enabled`, `onvif_enabled`). Les autres réglages sont enregistrés comme avant, de même que le retrait d'un droit. Il est aussi demandé pour activer `server_update_enabled` ou `aux_token_in_query` et pour changer `server_update_key`.

## Interfaces

`/api/status` répond toujours. Les autres demandent le jeton en `Authorization: Bearer` (`?token=` n'est lu qu'avec `aux_token_in_query` activé, désactivé d'usine : une adresse peut finir dans des journaux). Détails dans CONTRACT.md.

**Mise à jour envoyée par EH3D-SERVER** (désactivée d'usine) : `GET /api/v1/server-update` et `POST /api/v1/server-update/image`, sans connexion. Chaque requête porte une preuve faite avec la clé de ce nœud et un nonce à usage unique. L'image n'est installée qu'avec la signature des versions publiées, pour cette carte et plus récente, et elle est refusée tant que la broche tourne ou que la sortie de protection est maintenue. En mode `https`, ces deux routes ne répondent qu'en HTTPS : enregistrez le nœud dans EH3D-SERVER avec le schéma `https` et confirmez l'empreinte de son certificat. Testé sur ordinateur uniquement.

| Requête | Signification |
|---|---|
| `GET /api/status` | Toutes les lectures et l'auto-contrôle. |
| `POST /api/measure?samples=N` | Hauteur de table : médiane de plusieurs lectures. |
| `GET /stream` | MJPEG jusqu'à fermeture. |
| `GET /api/snapshot` | Un JPEG. |
| `GET\|POST /api/light` | État ou changement de l'anneau (`on`, `level`, `tone`, `color`, `sectors`, `cue`, `cue_ms`). |
| `POST /api/laser/calibrate?kind=offset\|xtalk\|reset&mm=N` | Étalonner le laser sur une cible plane (10 à 4000 mm) ; seulement si autorisé. |
| `POST /api/protect/ack` | Libérer une protection maintenue. |
| `rtsp://ADDRESS:554/stream1 + ONVIF` | Accès caméra avec `stream_user` et `stream_password` ; rien n'est servi sans mot de passe. |

API du panneau (utilisateur connecté) :

```text
GET  /api/v1/session status wifi/scan config head head/status users log ota/progress ota/copy ota/check
POST /api/v1/setup login logout users config/export reboot factory-reset time head/measure head/laser/calibrate head/protect/ack ota ota/signature ota/switch ota/copy ota/install ota/check
PUT  /api/v1/config head account
```

## Réglages

Modifiés dans le panneau ; les clés sont celles de `head.cfg.example`, qui les liste toutes.

| Clé | Défaut | Signification |
|---|---|---|
| `name` | `bungard-aux` | Nom du nœud. |
| `address` | — | Enregistrée mais non appliquée : l'adresse se règle sur la page Réseau (`ip.*`). |
| `port` | `80` | Enregistré mais non appliqué : le panneau et ONVIF répondent sur le port 80 (443 en HTTPS). |
| `token` | — | Jeton pour mesurer et voir la caméra. |
| `camera_enabled / camera_model` | `on / auto` | Caméra active et modèle. |
| `camera_width x camera_height` | `640 x 480` | Plus grande taille voulue. |
| `rtsp_enabled / rtsp_port / onvif_enabled` | `on / 554 / on` | Serveurs vidéo. |
| `stream_user / stream_password` | `viewer / —` | Accès caméra. |
| `stream_allow_plain` | `off` | Autoriser Basic et mots de passe en clair. |
| `stream_brake_tries` | `5` | Échecs avant blocage d'une source. |
| `laser_samples / laser_offset_mm` | `7 / 0` | Lectures par mesure et décalage au-dessus de la pointe. |
| `laser_range_min_mm - laser_range_max_mm` | `20 - 400` | Distance fiable, mm. |
| `laser_sigma_max_mm` | `0.15` | Dispersion maximale acceptée, mm. Le capteur du nœud donne des millimètres entiers : une dispersion jusqu'à 1 mm est toujours acceptée et aucune inférieure à 0,29 mm n'est annoncée. |
| `laser_calibration_enabled` | `off` | Autoriser l'étalonnage. |
| `rpm_pulses_per_rev / rpm_max` | `1 / 65000` | Impulsions par tour et vitesse d'alarme. |
| `rpm_input` | `digital` | Entrée `digital` ou `analog`. |
| `temp_sensor` | `none` | `none`, `ds18b20`, `ntc` ou `mlx90614`. |
| `temp_warn_c / temp_critical_c / temp_hysteresis_c` | `55 / 70 / 3` | Alerte, critique, hystérésis, °C. |
| `protect_output / protect_latch` | `on / off` | Sortie de protection et maintien jusqu'à acquittement. |
| `light_level / light_max_level / light_auto_off_s` | `60 / 80 / 600` | Niveau initial, plafond, extinction. |
| `allow_unsigned_upload` | `off` | Accepter une image non signée (établi seulement). |
| `server_update_enabled` | `off` | Accepter une mise à jour envoyée par EH3D-SERVER. |
| `server_update_key` | - | Clé qu'EH3D-SERVER a créée pour ce nœud, 64 caractères hexadécimaux ; écriture seule. |
| `aux_token_in_query` | `off` | Accepter le jeton d'accès dans l'adresse (`?token=`). |

## Sécurité et comportement à l'arrêt

- La sortie de protection est basse au démarrage et dès que le nœud ne tourne pas ; une coupure ou un plantage ouvre la ligne d'arrêt.
- Elle s'ouvre en survitesse, température critique ou capteur de température actif mais muet. Avec `protect_latch` elle reste ouverte jusqu'à acquittement.
- Avec `temp_sensor = none` ou sans capteur de vitesse, ces causes ne sont pas surveillées.
- L'étalonnage change toutes les lectures et reste coupé tant qu'un administrateur ne l'autorise pas.
- La caméra utilise Digest par défaut ; les échecs sont freinés.
- **La sortie de protection est une aide, pas une fonction de sécurité.** Laisser l'arrêt matériel de la machine tel quel.

## Codes d'erreur

Codes d'auto-contrôle (dans `selfcheck_codes` ; le verdict est `ok`, `warn` ou `fail`) :

| Code | Gravité | Signification |
|---|---|---|
| `AUX-C01` | fail | Caméra activée mais non démarrée. |
| `AUX-L01` | info | Aucune lecture laser depuis le démarrage. |
| `AUX-L02` | fail | Défaut du laser. |
| `AUX-L03` | warn | Dernière lecture trop ancienne. |
| `AUX-L04` | warn | Signal faible ou forte dispersion. |
| `AUX-L05` | info | Étalonnage autorisé. |
| `AUX-R01` | warn | Impulsions bruitées. |
| `AUX-R02` | fail | Au-dessus de `rpm_max`. |
| `AUX-R03` | fail | Marche ordonnée depuis plus de `rpm_start_ms` et 0 tr/min. Nécessite l'entrée marche (`spindle_run_gpio`) ; avec `rpm_require_pulses` la protection s'ouvre aussi (`no_pulses`) et reste ouverte jusqu'au retrait de l'ordre. |
| `AUX-R04` | fail | Mesure de vitesse activée sans broche GPIO. |
| `AUX-T01` | fail | Le capteur de température ne lit pas. |
| `AUX-T02` | warn | Broche tiède. |
| `AUX-T03` | fail | Broche chaude. |
| `AUX-T04` | warn | Plusieurs capteurs, aucun choisi (`temp_rom`). |
| `AUX-P01` | warn | Sortie de protection désactivée. |
| `AUX-P02` | warn | Sortie de protection ouverte. |
| `AUX-P03` | fail | Sortie de protection activée sans broche GPIO. |
| `AUX-S01` | warn | Anneau de LED introuvable. |
| `AUX-S02` | warn | Pas de jeton. |
| `AUX-S03` | info | RTSP/ONVIF actifs sans mot de passe. |
| `AUX-U01` | warn | Envois non signés acceptés (réglage d'atelier). |

Réponses des requêtes :

| Code | Signification |
|---|---|
| `too_few / too_noisy / out_of_range / no_readings` | Mesure inutilisable (`why`). |
| `too_fast / hot / sensor_silent / no_pulses` | Pourquoi la protection est ouverte. |
| `409 still_active` | La cause est toujours là. |
| `400 bad_request + key` | Un mot ne convient pas. |
| `503 no camera / no picture / no_light` | Caméra ou anneau absent. |

Refus du panneau web :

| Code | Signification |
|---|---|
| `403 outside_network` | La requête vient d'un réseau non autorisé. |
| `403 forbidden` | Votre rôle ne le permet pas. |
| `429 too_many_attempts` | Trop de mauvais mots de passe ; attendre `wait_s` secondes. |
| `403 password_again` | Cette action redemande le mot de passe. |
| `403 wrong_password` | Le mot de passe ressaisi est erroné. |
| `invalid` | Un réglage est faux ; `problems` nomme chaque champ. |
| `422 would_lock_out` | La nouvelle liste de réseaux autorisés vous exclurait. |
| `409 not_newer` | L'image n'est pas plus récente que celle en cours. |
| `wrong_firmware` | L'image est pour une autre carte, ou n'indique pas sa carte (ancienne image). |

## Dépannage

| Symptôme | Que vérifier ou faire |
|---|---|
| `AUX-C01` ou pas d'image. | Vérifier les broches caméra dans menuconfig, le modèle et la PSRAM. |
| Le laser ne lit jamais. | Définir les broches I2C (non définies d'origine), vérifier alimentation et `laser_enabled`. |
| La protection reste ouverte. | Lire `protect_reason` et `protect_latched` ; supprimer la cause puis acquitter. |
| RTSP refuse le lecteur. | Définir `stream_password` ; le lecteur doit utiliser Digest ; vérifier `admin_sources`. |
| Mesures refusées `too_noisy`. | Nettoyer le capteur, cible plane et mate, vérifier le montage. |
| 403 ou 429 côté programmes. | Source hors `admin_sources` ou freinée : attendre. |

## Limites

- Un seul point laser : l'inclinaison demande plusieurs mesures.
- Le nœud n'enregistre pas de vidéo.
- Le nœud ouvre seulement la ligne d'arrêt ; l'unité de commande arrête la machine.
- Réseau d'atelier de confiance seulement.

## Pas essayé sur du matériel

Caméra, laser, capteurs de température et de vitesse, anneau, sortie de protection, Ethernet, Wi-Fi, panneau et mise à jour : rien n'a tourné sur une carte. Le panneau a été exercé dans un navigateur contre un nœud factice.

Sur la première carte, suivre HARDWARE_CHECKLIST.md.
