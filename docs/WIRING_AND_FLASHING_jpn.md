# EH3D-NODE-BUNGARD-AUX: 配線と書き込みのガイド

[English](WIRING_AND_FLASHING.md) · [Español](WIRING_AND_FLASHING_spa.md) · [Deutsch](WIRING_AND_FLASHING_deu.md) · [Français](WIRING_AND_FLASHING_fra.md) · [Italiano](WIRING_AND_FLASHING_ita.md) · **日本語** · [中文](WIRING_AND_FLASHING_zho.md) · [Português](WIRING_AND_FLASHING_por.md)

[ユーザーマニュアル](USER_MANUAL_jpn.md)

> **ここに書かれていることは、基板、モジュール、機械のいずれでも試していません。** すべてソースコード、その設定、公開ファイルに基づきます。各ピンは基板の回路図とテスターで確認し、工具を外し、主電源スイッチに手を添えてください。これらは安全装置ではありません。

*ネイティブによる確認を受けていない翻訳です。正本は英語版です。*

このノードはドリルヘッドに載ります。カメラ、レーザー距離センサー、スピンドルの回転数と温度、保護出力を備えます。

## 1. 必要なもの

- ESP32-S3 基板: **s3-eth**（Waveshare ESP32-S3-ETH、W5500、有線）または **s3-wifi**（ESP32-S3-WROOM-1 N16R8、Wi-Fi のみ）。フラッシュ 16 MB、オクタル PSRAM。イメージは基板ごとに別です。
- データ通信対応の USB ケーブルと Python が入ったコンピューター。
- OV2640 または OV5640 カメラ。任意で VL53L1X レーザー、スピンドル回転センサー、温度センサー、WS2812 LED 8 個のリング、保護出力用のリレーかフォトカプラ。

## 2. 基板と電源

USB-C または 5 V ピンから給電します。Ethernet 基板は PoE 部があれば PoE も使えます。PoE と 5 V を同時に使わないでください。

ビルドのカメラと W5500 のピンは Waveshare ESP32-S3-ETH のものです。`s3-wifi` イメージも同じカメラピンを使うので、その基板では自分で配線し、1 本ずつ確認してください（GPIO 48 は基板の LED も駆動します）。

## 3. 配線: 入力と出力

**公開イメージには、レーザー、回転センサー、温度センサー、保護出力、LED リングのピンがありません（すべて `-1`）。** 公開ファイルで動くのはネットワーク、パネル、カメラだけです。それ以外はソースからビルドしてピンを設定します（書き込みの項を参照）。

| 部品 | GPIO |
|---|---|
| W5500 (s3-eth) | MOSI 11, MISO 12, SCLK 13, CS 14, INT 10, RST 9 |
| カメラ | XCLK 3, SIOD 48, SIOC 47, VSYNC 1, HREF 2, PCLK 39, D0-D7 41 45 46 42 40 38 15 18 |

| 部品 | ビルド設定（すべて -1） | 備考 |
|---|---|---|
| レーザー（VL53L1X） | AUX_I2C_SDA, AUX_I2C_SCL | 3.3 V |
| スピンドル回転センサー | AUX_RPM_GPIO / AUX_RPM_ANALOG_GPIO | 3.3 V; ADC1: GPIO 1-10 |
| DS18B20 | AUX_ONEWIRE_GPIO | 4.7 kΩ → 3.3 V |
| NTC | AUX_NTC_GPIO | ADC |
| MLX90614 | AUX_I2C_SDA, AUX_I2C_SCL | I2C |
| 保護出力 | AUX_PROTECT_GPIO | High = 回転可。リレーかフォトカプラ |
| LED リング | AUX_LIGHT_GPIO | 5 V, 330 Ω, 470 µF |

## 4. 物理停止

- **このノードには停止入力がありません。** 機械のハードウェア停止はそのままにします。
- 保護出力はスピンドルが回ってよい間だけ High で、起動時とノード停止中は Low です。無通電で自ら開くリレーかフォトカプラを介して停止ラインに入れてください。
- これは補助であり、安全機能ではありません。

## 5. ファームウェアの書き込み

以下のコマンドは `s3-eth` のファイルを使います。Wi-Fi 基板では `s3-eth` を `s3-wifi` に置き換えます。

[最新リリース](https://github.com/JuanenRac/EH3D-NODE-BUNGARD-AUX/releases/latest)から `eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin` と `eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin.sha256` を同じフォルダーにダウンロードします（執筆時点は 0.2.0。最新のファイル名を使ってください）。

PowerShell でダウンロードを確認します。2 つの値が一致しない場合、そのファイルは使わないでください。

```powershell
(Get-FileHash .\eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin -Algorithm SHA256).Hash.ToLower()
Get-Content .\eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin.sha256
```

esptool を入れ、データ通信対応の USB ケーブルで接続し、デバイスマネージャーでポートを調べます（`COM5` は例です）。ポートが現れない場合は BOOT を押したまま RESET を押し、BOOT を離します。書き込む前に `flash_id` が応答することを確認します。

```powershell
py -m pip install esptool
py -m esptool --chip esp32s3 -p COM5 flash_id
py -m esptool --chip esp32s3 -p COM5 write_flash 0x0 eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin
```

`-complete.bin` はアドレス `0x0` に書き込み、**保存された設定とユーザーを上書きします**。`-app.bin` はノード稼働後にパネルの Firmware ページで使うものです。

`.sig` はファームウェアが自身の更新時に検証する署名です。ケーブル書き込みでは検証されないため、SHA-256 を確認してください。

センサーと出力を使うには、リポジトリのコピーを ESP-IDF 5.5.5 でビルドし、メニュー `EH3D Bungard AUX` でピンを設定して書き込みます（公開イメージは置き換わります）:

```powershell
idf.py -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.board.s3-eth" set-target esp32s3
idf.py menuconfig
idf.py -p COM5 build flash
```

### 基板マークのないイメージと、ケーブルでの復旧

0.1.8 の次のリリースから、ノードは基板名のないファームウェアイメージをすべて拒否します（`wrong_firmware`）。パネルから送るファイル、GitHub のリリース、EH3D-SERVER が送るイメージ、もう一方のスロットの起動が対象です。**すでに公開されたイメージ（0.1.8 まで）にはマークがないため拒否されます**。新しいファームウェアのノードは、パネルからそれらに戻せません。古いファームウェアで動いているノードは、通常どおり新しいものに更新できます。

古いイメージに戻すとき、またはネットワーク経由で更新できないノードを復旧するときは、ケーブルを使います。上のコマンド（`write_flash 0x0`）で、お使いの基板の `-complete.bin` を書き込んでください。ケーブルではマークを確認しません。保存された設定とユーザーは上書きされるので、ノードがまだ応答するなら先に設定をエクスポートしてください。実機では未検証です。

## 6. 初回起動

ログとセットアップコードはチップの**ネイティブ USB ポート**（GPIO 19/20）に 115200 ボーで出力されます。USB が 2 つある基板では、USB シリアル変換側ではなくネイティブ側を使います。

1. シリアルモニターを開いて基板をリセットします。ユーザーがいない間、コードは 15 秒ごとに表示されます。
2. Wi-Fi ネットワーク `EH3D-SETUP-xxxxxx` に接続します。パスワードはそのコードです。
3. `http://192.168.4.1/` を開き、コードを入力して管理者を作成します。
4. 接続方法（有線または参加する Wi-Fi）とノード名を選びます。
5. Head ページでアクセストークン（8〜64 文字）、カメラの `stream_password`、取り付けたセンサーを設定します。

電源投入後 30 秒以内に BOOT を 8 秒間押し続けると、設定とユーザーが消去されます。

## 7. 確認方法

- シリアルログに `EH3D-NODE-BUNGARD-AUX` とバージョンが出ます。
- `http://アドレス/api/status` はトークンなしで応答し、測定値と自己診断の結果・コードを返します。
- `/stream` でカメラが見えます（トークン必要）。RTSP と ONVIF は `stream_password` 設定後のみ。
- 保護出力を配線した場合: ノードの電源オフ時に Low であることをテスターで確認します。
- コンピューターから読み取り専用の自己テスト:

```powershell
python tools/selftest.py --host NODE --token TOKEN --user admin --password PASS
```

## 8. 分かっていないこと

- 実基板でのセンサーと出力のピン: まだ何も決まっていません。
- センサードライバーは一度も動かしておらず、測定したこともありません。
- ヘッドへの取り付け方と、カメラと LED に必要な電流。
