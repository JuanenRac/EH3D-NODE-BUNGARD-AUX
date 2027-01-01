# EH3D-NODE-BUNGARD-AUX: guia de cablagem e gravação

[English](WIRING_AND_FLASHING.md) · [Español](WIRING_AND_FLASHING_spa.md) · [Deutsch](WIRING_AND_FLASHING_deu.md) · [Français](WIRING_AND_FLASHING_fra.md) · [Italiano](WIRING_AND_FLASHING_ita.md) · [日本語](WIRING_AND_FLASHING_jpn.md) · [中文](WIRING_AND_FLASHING_zho.md) · **Português**

[Manual do utilizador](USER_MANUAL_por.md)

> **Nada do que aqui se descreve foi experimentado numa placa, num módulo ou numa máquina.** Tudo vem do código-fonte, das suas definições e dos ficheiros publicados. Confirme cada pino com o esquema da sua placa e com um multímetro, retire a ferramenta e mantenha uma mão no interruptor geral. Nada disto é um sistema de segurança.

*Tradução sem revisão de um falante nativo; a página em inglês é a referência.*

Este nó vai na cabeça de furação: câmara, sensor laser de distância, velocidade e temperatura do fuso, saída de proteção.

## 1. O que é preciso

- Uma placa ESP32-S3: **s3-eth** (Waveshare ESP32-S3-ETH, W5500, cabo) ou **s3-wifi** (ESP32-S3-WROOM-1 N16R8, só Wi-Fi). 16 MB de flash e PSRAM octal. Cada imagem é para uma só placa.
- Um cabo USB de dados e um computador com Python.
- Uma câmara OV2640 ou OV5640; opcionalmente um laser VL53L1X, um sensor de velocidade do fuso, um sensor de temperatura, um anel de oito LED WS2812 e um relé ou optoacoplador para a saída de proteção.

## 2. Placa e alimentação

Alimente a placa por USB-C ou pelo pino de 5 V; a placa Ethernet também aceita PoE se tiver o módulo PoE. Nunca PoE e 5 V ao mesmo tempo.

Os pinos da câmara e do W5500 na compilação são os da Waveshare ESP32-S3-ETH. A imagem `s3-wifi` usa os mesmos pinos de câmara: nessa placa tem de os ligar à mão e confirmar cada um (o GPIO 48 também comanda o LED da placa).

## 3. Cablagem: entradas e saídas

**As imagens publicadas não têm pino para o laser, o sensor de velocidade, o de temperatura, a saída de proteção nem o anel de LED (todos `-1`).** Com elas só podem funcionar a rede, o painel e a câmara. Para o resto, compile a partir do código e defina os pinos (ver Gravação).

| Parte | GPIO |
|---|---|
| W5500 (s3-eth) | MOSI 11, MISO 12, SCLK 13, CS 14, INT 10, RST 9 |
| Câmara | XCLK 3, SIOD 48, SIOC 47, VSYNC 1, HREF 2, PCLK 39, D0-D7 41 45 46 42 40 38 15 18 |

| Parte | Definição de compilação (todas -1) | Notas |
|---|---|---|
| Laser (VL53L1X) | AUX_I2C_SDA, AUX_I2C_SCL | 3.3 V |
| Sensor de velocidade do fuso | AUX_RPM_GPIO / AUX_RPM_ANALOG_GPIO | 3.3 V; ADC1: GPIO 1-10 |
| DS18B20 | AUX_ONEWIRE_GPIO | 4.7 kΩ → 3.3 V |
| NTC | AUX_NTC_GPIO | ADC |
| MLX90614 | AUX_I2C_SDA, AUX_I2C_SCL | I2C |
| Saída de proteção | AUX_PROTECT_GPIO | alto = pode rodar; relé ou optoacoplador |
| Anel de LED | AUX_LIGHT_GPIO | 5 V, 330 Ω, 470 µF |

## 4. Paragem física

- **Este nó não tem entrada de paragem.** A paragem física da máquina fica como está.
- A saída de proteção está alta só enquanto o fuso pode rodar, e baixa no arranque e sempre que o nó não funcione. Intercale-a na linha de paragem com um relé ou optoacoplador que abra sozinho sem corrente.
- É uma ajuda, não uma função de segurança.

## 5. Gravação do firmware

Os comandos abaixo usam o ficheiro `s3-eth`. Para a placa Wi-Fi troque `s3-eth` por `s3-wifi`.

Transfira `eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin` e `eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin.sha256` para a mesma pasta a partir da [última release](https://github.com/JuanenRac/EH3D-NODE-BUNGARD-AUX/releases/latest) (0.2.0 à data da escrita; use os nomes mais recentes).

Verifique a transferência no PowerShell. Os dois valores têm de ser iguais; caso contrário não use o ficheiro.

```powershell
(Get-FileHash .\eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin -Algorithm SHA256).Hash.ToLower()
Get-Content .\eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin.sha256
```

Instale o esptool, ligue a placa com um cabo USB de dados e procure a porta no Gestor de Dispositivos (`COM5` é um exemplo). Se a porta não aparecer, mantenha BOOT, prima RESET e largue BOOT. `flash_id` deve responder antes de gravar.

```powershell
py -m pip install esptool
py -m esptool --chip esp32s3 -p COM5 flash_id
py -m esptool --chip esp32s3 -p COM5 write_flash 0x0 eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin
```

O ficheiro `-complete.bin` é gravado no endereço `0x0` e **apaga as definições e utilizadores guardados**. O `-app.bin` serve apenas a página Firmware do painel, com o nó já a funcionar.

Os ficheiros `.sig` são as assinaturas que o firmware verifica nas suas próprias atualizações; a gravação por cabo não as verifica, por isso confirme o SHA-256.

Para usar sensores e saídas, compile com ESP-IDF 5.5.5 numa cópia do repositório, defina os pinos no menu `EH3D Bungard AUX` e grave (substitui a imagem publicada):

```powershell
idf.py -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.board.s3-eth" set-target esp32s3
idf.py menuconfig
idf.py -p COM5 build flash
```

### Imagens sem marca de placa e recuperação por cabo

A partir da versão a seguir à 0.1.8, o nó recusa qualquer imagem de firmware que não indique a sua placa (`wrong_firmware`): um ficheiro enviado a partir do painel, uma versão do GitHub, uma imagem enviada pelo EH3D-SERVER e o arranque da outra partição. **As imagens já publicadas (até à 0.1.8) não têm marca e são recusadas**, pelo que um nó com o firmware novo não pode voltar a elas a partir do painel. Um nó com um firmware anterior atualiza-se para o novo como habitualmente.

Para repor uma imagem antiga, ou recuperar um nó que não pode ser atualizado pela rede, use o cabo: grave o `-complete.bin` da sua placa com os comandos acima (`write_flash 0x0`). O cabo não verifica a marca. Substitui as definições e os utilizadores guardados, por isso exporte antes as definições se o nó ainda responder. Não experimentado numa placa.

## 6. Primeiro arranque

O registo e o código de instalação saem pela **porta USB nativa** do chip (GPIO 19/20), a 115200 baud, em qualquer monitor série. Numa placa com duas tomas USB use a nativa, não a da ponte USB-série.

1. Abra o monitor série e reinicie a placa. Enquanto não houver utilizador, o código é escrito a cada 15 segundos.
2. Ligue-se à rede Wi-Fi `EH3D-SETUP-xxxxxx`; a palavra-passe é esse código.
3. Abra `http://192.168.4.1/`, introduza o código e crie o administrador.
4. Escolha o acesso (cabo ou a Wi-Fi a usar) e o nome do nó.
5. Na página Cabeça defina o token de acesso (8 a 64 caracteres), o `stream_password` da câmara e os sensores montados.

Manter BOOT 8 segundos nos primeiros 30 segundos após ligar apaga definições e utilizadores.

## 7. Como verificar

- O registo série mostra `EH3D-NODE-BUNGARD-AUX` e a versão.
- `http://ENDEREÇO/api/status` responde sem token: leituras e veredicto do autodiagnóstico com os códigos.
- `/stream` mostra a câmara (com o token); RTSP e ONVIF só depois de definir `stream_password`.
- Com a saída de proteção ligada: confirme com o multímetro que está baixa com o nó desligado.
- Autoteste só de leitura a partir de um computador:

```powershell
python tools/selftest.py --host NODE --token TOKEN --user admin --password PASS
```

## 8. O que não se sabe

- Os pinos dos sensores e saídas numa placa real: nenhum foi escolhido.
- Nenhum controlador de sensor foi executado e nunca se fez uma medição.
- A montagem na cabeça e a corrente que a câmara e os LED precisam.
