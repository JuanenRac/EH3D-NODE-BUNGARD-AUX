# EH3D-NODE-BUNGARD-AUX: manual do utilizador

[English](USER_MANUAL.md) · [Español](USER_MANUAL_spa.md) · [Deutsch](USER_MANUAL_deu.md) · [Français](USER_MANUAL_fra.md) · [Italiano](USER_MANUAL_ita.md) · [日本語](USER_MANUAL_jpn.md) · [中文](USER_MANUAL_zho.md) · **Português**

**[Guia de cablagem e gravação](WIRING_AND_FLASHING_por.md)**

Firmware para um ESP32-S3 montado na cabeça de um berbequim Bungard CCD: mede a altura da mesa com um sensor de distância a laser, mostra o trabalho por uma câmara (MJPEG, RTSP, ONVIF) com anel de LED, lê velocidade e temperatura da árvore e abre uma saída de proteção quando a árvore não deve rodar.

Estado: regras testadas num computador, o firmware compila. **Nunca foi gravado nem executado numa placa; nunca se fez uma medição.**

## Cablagem

**Todos os pinos e ligações seguintes são os que o código define. Nenhum foi verificado numa placa real: considere-os por confirmar e verifique-os com o esquema da placa e um multímetro.**

Os valores da câmara e do W5500 são os da Waveshare ESP32-S3-ETH. Todos os pinos de sensores e saídas valem `-1` (sem ligação) até os definir no painel (página da cabeça, «Pinos da cabeça»); os pinos ficam guardados no nó, sobrevivem a uma atualização e aplicam-se após reiniciar. Uma imagem compilada por si pode partir dos pinos de `idf.py menuconfig` (menu `EH3D Bungard AUX`).

| Peça | Ligação | Significado |
|---|---|---|
| Rede por cabo | W5500 SPI: MOSI 11, MISO 12, SCLK 13, CS 14, INT 10, RST 9 | Só em `s3-eth`; `s3-wifi` usa Wi-Fi. |
| Câmara | XCLK 3, SDA 48, SCL 47, VSYNC 1, HREF 2, PCLK 39, D0-D7 41 45 46 42 40 38 15 18 | OV2640 ou OV5640 (os tamanhos grandes precisam de PSRAM). |
| Laser | I2C: AUX_I2C_SDA, AUX_I2C_SCL = -1 | VL53L1X. Nessa placa a câmara usa os GPIO 41 e 42, por isso os pinos I2C não estão definidos. |
| Sensor de velocidade | AUX_RPM_GPIO / AUX_RPM_ANALOG_GPIO = -1 | Sensor Hall ou disco ranhurado. |
| Temperatura | AUX_ONEWIRE_GPIO / AUX_NTC_GPIO / I2C = -1 | DS18B20, divisor NTC ou MLX90614. |
| Saída de proteção | AUX_PROTECT_GPIO = -1 | Alta só enquanto a árvore pode rodar. Ligar à linha de paragem por relé ou optoacoplador que abra sem alimentação. |
| Anel de LED | AUX_LIGHT_GPIO = -1 | Oito WS2812 num fio de dados. |

## Primeira configuração

1. Obtenha a imagem da placa (`s3-eth` ou `s3-wifi`) na release ou compile-a com ESP-IDF 5.5.5. `-complete.bin` grava-se no endereço 0 por cabo; `-app.bin` é a que o painel aceita. Ainda nenhuma imagem foi gravada numa placa.
2. Se compilar a imagem, defina primeiro os pinos da placa em menuconfig.
3. Na página Cabeça defina o token (8 a 64 caracteres), `stream_password` para a câmara e os sensores montados.
4. Um nó sem utilizadores abre a rede Wi-Fi `EH3D-SETUP-xxxxxx`. A sua palavra-passe é o código de configuração, mostrado apenas na consola USB (repetido a cada 15 s).
5. Ligue-se, abra `http://192.168.4.1/`, introduza o código e crie o administrador.
6. Defina a ligação (cabo ou a Wi-Fi a que se junta) e o nome do nó.

Manter BOOT 8 s nos primeiros 30 s após ligar apaga definições e utilizadores.

## Painel web

HTTP na porta 80 e HTTPS na 443 com um certificado que o próprio nó cria (modo `http`, `both` ou `https`; por predefinição `both`). Oito idiomas. Funções: administrador (tudo) e leitor (só lê). Palavras-passe erradas são travadas e pedidos de redes não permitidas (`admin_sources`) são recusados. No modo `https` o HTTP simples só redireciona: nenhuma rota que peça um token ou uma chave responde por ele, e se o servidor HTTPS não puder arrancar, o painel continua em HTTP para ser reparado mas as rotas dos programas ficam fechadas. Um programa que só fala HTTP, incluindo o EH3D-SERVER, já não consegue ler o estado nem as medidas. O ONVIF e a fotografia são anunciados como `https://` com o certificado do próprio nó, que muitos visualizadores recusam. Para isso use `both`. O vídeo RTSP não é HTTP e não muda. O modo web e `admin_sources` não têm campo no painel: só se alteram pela API.

| Página | Significado |
|---|---|
| Summary / Overview | Estado em direto de câmara, laser, velocidade, temperatura, proteção e autoverificação. |
| Head | Todas as definições de câmara, vídeo, laser, árvore, luz e proteção; medir, calibrar o laser, reconhecer a proteção. |
| Network / Wi-Fi | Ethernet ou Wi-Fi, DHCP ou endereço fixo, nome de anfitrião, ponto de acesso, redes de reserva. |
| Users | Criar, alterar e eliminar utilizadores e funções; alterar a própria palavra-passe (8 a 64 caracteres). |
| Firmware / Update | As duas ranhuras de firmware; carregar uma imagem, instalar a partir da release do GitHub, mudar ou copiar ranhura. |
| Log | O registo do nó. |
| System | Reinício, reposição de fábrica, reinício periódico, fuso horário e NTP, exportar e importar definições (a exportação contém segredos: guarde-a em privado). Qualquer reinício pedido por uma pessoa (reiniciar, repor de fábrica, outra ranhura, enviar um firmware ou instalá-lo do GitHub) é recusado enquanto o eixo-árvore roda ou a saída de proteção está retida; o reinício periódico espera. |
| Help / About | Um tópico de ajuda por página. |

**Algumas ações pedem novamente a palavra-passe.** A sessão aberta não basta para: criar um utilizador, alterar qualquer palavra-passe (a própria também), tornar alguém administrador, repor o nó de fábrica ou alterar `protect_output`, `protect_latch`, `temp_sensor`, `temp_rom`, `temp_critical_c`, `temp_stale_ms`, `temp_warn_c`, `temp_hysteresis_c`, `ntc_*`, `rpm_enabled`, `rpm_max`, `rpm_pulses_per_rev`, `rpm_stale_ms`, `rpm_hysteresis`, `rpm_require_pulses`, `rpm_start_ms`, `spindle_run_*`, `rpm_input`, `rpm_edge`, `rpm_auto_threshold`, `rpm_threshold_*`, `stream_brake_*`, ou ativar `stream_allow_plain`, `laser_calibration_enabled` ou `allow_unsigned_upload`. O nó pede a palavra-passe de quem iniciou sessão e verifica-a ele próprio (`password_again` no corpo do pedido; `current` ao alterar a própria palavra-passe). As palavras-passe erradas contam para o mesmo limite do início de sessão, e a palavra-passe nunca é guardada nem registada. Também é pedida para exportar as definições (o ficheiro contém os segredos; `POST /api/v1/config/export`), eliminar um utilizador, alterar o token de acesso (`token`, `stream_user`, `stream_password`) e alterar uma definição de rede (`uplink`, `ip.*`, `ap.*`, `sta.*`, `node.id`, `node.hostname`, `web.*`, `address`, `port`, `rtsp_port`, `rtsp_enabled`, `onvif_enabled`). As restantes definições são guardadas como antes, tal como retirar um direito. Também é pedida para ativar `server_update_enabled` ou `aux_token_in_query` e para alterar `server_update_key`.

## Interfaces

`/api/status` responde sempre. Os outros exigem o token como `Authorization: Bearer` (`?token=` só é lido com `aux_token_in_query` ligado, desligado de fábrica: um endereço pode ficar em registos). Detalhes em CONTRACT.md.

**Atualização enviada pelo EH3D-SERVER** (desligada de fábrica): `GET /api/v1/server-update` e `POST /api/v1/server-update/image`, sem iniciar sessão. Cada pedido leva uma prova feita com a chave deste nó e um número de utilização única. A imagem só é instalada com a assinatura das versões publicadas, para esta placa e mais recente, e é recusada enquanto o fuso roda ou a saída de proteção está retida. No modo `https` estas duas rotas só respondem por HTTPS: registe o nó no EH3D-SERVER com o esquema `https` e confirme a impressão digital do seu certificado. Testado apenas num computador.

| Pedido | Significado |
|---|---|
| `GET /api/status` | Todas as leituras e a autoverificação. |
| `POST /api/measure?samples=N` | Altura da mesa: mediana de várias leituras. |
| `GET /stream` | MJPEG até o visualizador fechar. |
| `GET /api/snapshot` | Um JPEG. |
| `GET\|POST /api/light` | Estado ou alteração do anel (`on`, `level`, `tone`, `color`, `sectors`, `cue`, `cue_ms`). |
| `POST /api/laser/calibrate?kind=offset\|xtalk\|reset&mm=N` | Calibrar o laser num alvo plano (10 a 4000 mm); só se permitido. |
| `POST /api/protect/ack` | Libertar uma proteção retida. |
| `rtsp://ADDRESS:554/stream1 + ONVIF` | Acesso à câmara com `stream_user` e `stream_password`; sem palavra-passe nada é servido. |

API do painel (utilizador autenticado):

```text
GET  /api/v1/session status wifi/scan config head head/status users log ota/progress ota/copy ota/check
POST /api/v1/setup login logout users config/export reboot factory-reset time head/measure head/laser/calibrate head/protect/ack ota ota/signature ota/switch ota/copy ota/install ota/check
PUT  /api/v1/config head account
```

## Definições

Editam-se no painel; as chaves são as de `head.cfg.example`, que as lista todas.

| Chave | Predefinição | Significado |
|---|---|---|
| `name` | `bungard-aux` | Nome do nó. |
| `address` | — | Guardado mas não aplicado: o endereço define-se na página Rede (`ip.*`). |
| `port` | `80` | Guardada mas não aplicada: o painel e o ONVIF respondem na porta 80 (443 em HTTPS). |
| `token` | — | Token para medir e ver a câmara. |
| `camera_enabled / camera_model` | `on / auto` | Câmara ligada e modelo. |
| `camera_width x camera_height` | `640 x 480` | Maior tamanho pretendido. |
| `rtsp_enabled / rtsp_port / onvif_enabled` | `on / 554 / on` | Servidores de vídeo. |
| `stream_user / stream_password` | `viewer / —` | Acesso à câmara. |
| `stream_allow_plain` | `off` | Permitir Basic e palavras-passe em claro. |
| `stream_brake_tries` | `5` | Acessos errados antes de bloquear. |
| `laser_samples / laser_offset_mm` | `7 / 0` | Leituras por medição e desvio acima da ponta. |
| `laser_range_min_mm - laser_range_max_mm` | `20 - 400` | Distância fiável, mm. |
| `laser_sigma_max_mm` | `0.15` | Dispersão máxima aceite, mm. O sensor do nó dá milímetros inteiros, por isso uma dispersão até 1 mm é sempre aceite e nunca se indica uma inferior a 0,29 mm. |
| `laser_calibration_enabled` | `off` | Permitir calibração. |
| `rpm_pulses_per_rev / rpm_max` | `1 / 65000` | Impulsos por volta e velocidade de alarme. |
| `rpm_input` | `digital` | Entrada `digital` ou `analog`. |
| `temp_sensor` | `none` | `none`, `ds18b20`, `ntc` ou `mlx90614`. |
| `temp_warn_c / temp_critical_c / temp_hysteresis_c` | `55 / 70 / 3` | Aviso, crítico, histerese, °C. |
| `protect_output / protect_latch` | `on / off` | Saída de proteção e se fica aberta até reconhecer. |
| `light_level / light_max_level / light_auto_off_s` | `60 / 80 / 600` | Nível inicial, teto, desligar automático. |
| `allow_unsigned_upload` | `off` | Aceitar imagem sem assinatura (só bancada). |
| `server_update_enabled` | `off` | Aceitar uma atualização enviada pelo EH3D-SERVER. |
| `server_update_key` | - | Chave que o EH3D-SERVER criou para este nó, 64 caracteres hexadecimais; só de escrita. |
| `aux_token_in_query` | `off` | Aceitar o token de acesso no endereço (`?token=`). |

## Segurança e comportamento de paragem

- A saída de proteção está baixa no arranque e sempre que o nó não funciona; uma falha de energia ou um bloqueio abre a linha de paragem.
- Abre por excesso de velocidade, temperatura crítica ou sensor de temperatura ativo mas mudo. Com `protect_latch` fica aberta até reconhecer.
- Com `temp_sensor = none` ou sem sensor de velocidade, essas causas não são vigiadas.
- A calibração altera todas as leituras e está desligada até um administrador a permitir.
- A câmara usa Digest por predefinição; acessos errados são travados.
- **A saída de proteção é uma ajuda, não uma função de segurança.** Mantenha a paragem física da máquina como está.

## Códigos de erro

Códigos de autoverificação (em `selfcheck_codes`; o veredicto é `ok`, `warn` ou `fail`):

| Código | Gravidade | Significado |
|---|---|---|
| `AUX-C01` | fail | Câmara ligada mas não arrancou. |
| `AUX-L01` | info | Sem leitura do laser desde o arranque. |
| `AUX-L02` | fail | Avaria do laser. |
| `AUX-L03` | warn | Última leitura demasiado antiga. |
| `AUX-L04` | warn | Sinal fraco ou muita dispersão. |
| `AUX-L05` | info | Calibração permitida. |
| `AUX-R01` | warn | Impulsos com ruído. |
| `AUX-R02` | fail | Acima de `rpm_max`. |
| `AUX-R03` | fail | Mandada rodar há mais de `rpm_start_ms` e lê 0 rpm. Precisa da entrada de marcha (`spindle_run_gpio`); com `rpm_require_pulses` a proteção também abre (`no_pulses`) e fica aberta até a ordem ser retirada. |
| `AUX-R04` | fail | Medição de velocidade ligada sem pino. |
| `AUX-T01` | fail | O sensor de temperatura não lê. |
| `AUX-T02` | warn | Árvore morna. |
| `AUX-T03` | fail | Árvore quente. |
| `AUX-T04` | warn | Vários sensores e nenhum escolhido (`temp_rom`). |
| `AUX-P01` | warn | Saída de proteção desativada. |
| `AUX-P02` | warn | Saída de proteção aberta. |
| `AUX-P03` | fail | Saída de proteção ligada sem pino. |
| `AUX-S01` | warn | Anel de LED não encontrado. |
| `AUX-S02` | warn | Sem token. |
| `AUX-S03` | info | RTSP/ONVIF ligados sem palavra-passe. |
| `AUX-U01` | warn | Carregamentos sem assinatura aceites (definição de bancada). |

Respostas dos pedidos:

| Código | Significado |
|---|---|
| `too_few / too_noisy / out_of_range / no_readings` | A medição não serve (`why`). |
| `too_fast / hot / sensor_silent / no_pulses` | Porque a proteção está aberta. |
| `409 still_active` | A causa mantém-se. |
| `400 bad_request + key` | Uma palavra não serve. |
| `503 no camera / no picture / no_light` | Falta a câmara ou o anel. |

Recusas do painel web:

| Código | Significado |
|---|---|
| `403 outside_network` | O pedido vem de uma rede não permitida. |
| `403 forbidden` | A sua função não permite isto. |
| `429 too_many_attempts` | Demasiadas palavras-passe erradas; espere `wait_s` segundos. |
| `403 password_again` | Esta ação pede novamente a palavra-passe. |
| `403 wrong_password` | A palavra-passe repetida está errada. |
| `invalid` | Uma definição está errada; `problems` indica cada campo. |
| `422 would_lock_out` | A nova lista de redes permitidas deixá-lo-ia de fora. |
| `409 not_newer` | A imagem não é mais recente do que a que está a correr. |
| `wrong_firmware` | A imagem é para outra placa, ou não indica a placa (imagem antiga). |

## Resolução de problemas

| Sintoma | O que verificar ou fazer |
|---|---|
| `AUX-C01` ou sem imagem. | Verificar os pinos da câmara em menuconfig, o modelo e a PSRAM. |
| O laser nunca lê. | Definir os pinos I2C (vêm por definir), verificar alimentação e `laser_enabled`. |
| A proteção continua aberta. | Ler `protect_reason` e `protect_latched`; remover a causa e reconhecer. |
| O RTSP recusa o leitor. | Definir `stream_password`; o leitor tem de usar Digest; verificar `admin_sources`. |
| Medições recusadas `too_noisy`. | Limpar o sensor, alvo plano e mate, verificar a montagem. |
| 403 ou 429 nos programas. | Origem fora de `admin_sources` ou travada: esperar. |

## Limites

- Um só ponto laser: a inclinação exige várias medições.
- O nó não grava vídeo.
- O nó apenas abre a linha de paragem; quem para a máquina é a unidade de controlo.
- Só rede de oficina de confiança.

## Não experimentado em hardware

Câmara, laser, sensores de temperatura e velocidade, anel, saída de proteção, Ethernet, Wi-Fi, painel e atualização: nada correu numa placa. O painel foi exercitado num navegador contra um nó fingido.

Na primeira placa siga HARDWARE_CHECKLIST.md.
