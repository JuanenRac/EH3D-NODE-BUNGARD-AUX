# EH3D-NODE-BUNGARD-AUX: ユーザーマニュアル

[English](USER_MANUAL.md) · [Español](USER_MANUAL_spa.md) · [Deutsch](USER_MANUAL_deu.md) · [Français](USER_MANUAL_fra.md) · [Italiano](USER_MANUAL_ita.md) · **日本語** · [中文](USER_MANUAL_zho.md) · [Português](USER_MANUAL_por.md)

**[配線と書き込みのガイド](WIRING_AND_FLASHING_jpn.md)**

Bungard CCD ドリル機のヘッドに載せる ESP32-S3 用ファームウェアです。レーザー距離センサーでテーブル高さを測り、カメラ（MJPEG、RTSP、ONVIF）と LED リングで作業を映し、スピンドルの回転数と温度を読み、スピンドルを回してはならないときは保護出力を開きます。

状況: ルールは PC 上でテストされ、ファームウェアはビルドできます。**基板への書き込みも実行も一度もなく、測定したこともありません。**

## 配線

**以下のピンと接続はすべてコードで定義されている値です。実際の基板で確認されたものは一つもありません。未確認として扱い、基板の回路図とテスターで確認してください。**

カメラと W5500 の初期値は Waveshare ESP32-S3-ETH のものです。センサーと出力のピンは、パネル（ヘッドのページの「ヘッドのピン」）で設定するまですべて `-1`（未配線）です。ピンはノードに保存され、更新後も残り、再起動後に有効になります。自分でビルドしたイメージは、`idf.py menuconfig`（メニュー `EH3D Bungard AUX`）のピンから始められます。

| 部品 | 接続 | 意味 |
|---|---|---|
| 有線ネットワーク | W5500 SPI: MOSI 11, MISO 12, SCLK 13, CS 14, INT 10, RST 9 | `s3-eth` のみ。`s3-wifi` は Wi-Fi を使います。 |
| カメラ | XCLK 3, SDA 48, SCL 47, VSYNC 1, HREF 2, PCLK 39, D0-D7 41 45 46 42 40 38 15 18 | OV2640 または OV5640（大きいサイズは PSRAM が必要）。 |
| レーザー | I2C: AUX_I2C_SDA, AUX_I2C_SCL = -1 | VL53L1X。この基板ではカメラが GPIO 41 と 42 を使うため、I2C ピンは未設定です。 |
| 回転センサー | AUX_RPM_GPIO / AUX_RPM_ANALOG_GPIO = -1 | ホールセンサーまたはスリット円板。 |
| 温度 | AUX_ONEWIRE_GPIO / AUX_NTC_GPIO / I2C = -1 | DS18B20、NTC 分圧、または MLX90614。 |
| 保護出力 | AUX_PROTECT_GPIO = -1 | スピンドルが回ってよい間だけ High。無通電で開くリレーかフォトカプラを介して停止線に接続します。 |
| LED リング | AUX_LIGHT_GPIO = -1 | 1 本のデータ線に WS2812 を 8 個。 |

## 初期設定

1. 基板（`s3-eth` または `s3-wifi`）用のイメージをリリースから取得するか、ESP-IDF 5.5.5 でビルドします。`-complete.bin` はケーブルでアドレス 0 に書き込みます。`-app.bin` はパネルで受け付ける形式です。これまで基板に書き込まれたイメージはありません。
2. イメージを自分でビルドする場合は、先に menuconfig で基板のピンを設定します。
3. 「ヘッド」ページでアクセストークン（8〜64 文字）、カメラ用の `stream_password`、取り付けたセンサーを設定します。
4. ユーザーがいないノードは Wi-Fi ネットワーク `EH3D-SETUP-xxxxxx` を開きます。パスワードは設定コードで、USB コンソールにのみ表示されます（15 秒ごとに繰り返し）。
5. 接続して `http://192.168.4.1/` を開き、コードを入力して管理者を作成します。
6. 接続方法（ケーブルまたは参加する Wi-Fi）とノード名を設定します。

電源投入後 30 秒以内に BOOT を 8 秒間押し続けると、設定とユーザーが消去されます。

## Web パネル

ポート 80 で HTTP、443 で HTTPS（証明書はノード自身が生成。モードは `http`、`both`、`https`、初期値 `both`）。8 言語。役割は管理者（すべて）と閲覧者（参照のみ）。誤ったパスワードは速度制限され、許可されていないネットワーク（`admin_sources`）からのリクエストは拒否されます。`https` モードでは平文の HTTP はリダイレクトするだけです。トークンや鍵を必要とする経路は HTTP では応答しません。HTTPS サーバーを起動できない場合、パネルは修復のため HTTP のまま残りますが、プログラム用の経路は閉じたままです。HTTP しか話さないプログラム（EH3D-SERVER を含む）は状態や測定値を読めなくなります。ONVIF とスナップショットはノード自身の証明書を使う `https://` として通知されますが、多くのビューアーはこれを拒否します。それらには `both` を使ってください。RTSP 映像は HTTP ではないため変わりません。Web のモードと `admin_sources` はパネルに入力欄がなく、API でのみ変更します。

| ページ | 意味 |
|---|---|
| Summary / Overview | カメラ、レーザー、回転数、温度、保護出力、自己診断の現在値。 |
| Head | カメラ、映像、レーザー、スピンドル、照明、保護のすべての設定。測定、レーザー校正、保護出力の確認。 |
| Network / Wi-Fi | 有線または Wi-Fi、DHCP または固定アドレス、ホスト名、アクセスポイント、予備ネットワーク。 |
| Users | ユーザーと役割の作成・変更・削除、自分のパスワード変更（8〜64 文字）。 |
| Firmware / Update | 2 つのファームウェアスロット。イメージのアップロード、GitHub リリースからの導入、スロットの切り替えやコピー。 |
| Log | ノードのログ。 |
| System | 再起動、工場出荷状態への初期化、定期再起動、タイムゾーンと NTP、設定のエクスポートとインポート（エクスポートには秘密情報が含まれるため非公開にしてください）。人が要求する再起動（再起動、工場出荷状態へのリセット、別スロット、ファームウェアのアップロード、GitHub からのインストール）は、スピンドルの回転中や保護出力の保持中は拒否されます。定期再起動は待機します。 |
| Help / About | 各ページのヘルプ項目。 |

**一部の操作ではパスワードの再入力が必要です。** ログイン中のセッションだけでは、次のことはできません：ユーザーの作成、パスワードの変更（自分のものも含む）、管理者権限の付与、工場出荷状態への初期化、そして`protect_output`、`protect_latch`、`temp_sensor`、`temp_rom`、`temp_critical_c`、`temp_stale_ms`、`temp_warn_c`、`temp_hysteresis_c`、`ntc_*`、`rpm_enabled`、`rpm_max`、`rpm_pulses_per_rev`、`rpm_stale_ms`、`rpm_hysteresis`、`rpm_require_pulses`、`rpm_start_ms`、`spindle_run_*`、`rpm_input`、`rpm_edge`、`rpm_auto_threshold`、`rpm_threshold_*`、`stream_brake_*` の変更、または `stream_allow_plain`、`laser_calibration_enabled`、`allow_unsigned_upload` の有効化。ノードがログインしているユーザーのパスワードを求め、ノード自身が確認します（リクエスト本文の `password_again`。自分のパスワードを変える場合は `current`）。誤ったパスワードはログインと同じ回数制限に数えられ、パスワードは保存も記録もされません。設定のエクスポート（ファイルには秘密情報が含まれます。`POST /api/v1/config/export`）、ユーザーの削除、アクセストークン（`token`, `stream_user`, `stream_password`）の変更、ネットワーク設定（`uplink`, `ip.*`, `ap.*`, `sta.*`, `node.id`, `node.hostname`, `web.*`, `address`, `port`, `rtsp_port`, `rtsp_enabled`, `onvif_enabled`）の変更でも再入力が必要です。ほかの設定と権限の取り下げはこれまでどおりです。`server_update_enabled` または `aux_token_in_query` の有効化と `server_update_key` の変更でも求められます。

## インターフェース

`/api/status` は常に応答します。その他は `Authorization: Bearer` のトークンが必要です（`?token=` は `aux_token_in_query` がオンの場合のみ読み取ります。出荷時はオフです。アドレスはログに残ることがあります）。詳細は CONTRACT.md。

**EH3D-SERVER から送られる更新**（出荷時はオフ）：`GET /api/v1/server-update` と `POST /api/v1/server-update/image`。ログインは不要です。各リクエストには、このノードのキーと一度限りのノンスで作った証明が必要です。イメージはリリースの署名があり、このボード用で、より新しい場合だけインストールされ、スピンドルの回転中や保護出力の保持中は拒否されます。`https` モードではこの 2 つの経路は HTTPS でのみ応答します。EH3D-SERVER にノードをスキーム `https` で登録し、証明書のフィンガープリントを確認してください。コンピューター上でのみテスト済みです。

| リクエスト | 意味 |
|---|---|
| `GET /api/status` | 全読み取り値と自己診断。 |
| `POST /api/measure?samples=N` | テーブル高さ: 複数回の中央値。 |
| `GET /stream` | 閲覧側が閉じるまで MJPEG。 |
| `GET /api/snapshot` | JPEG 1 枚。 |
| `GET\|POST /api/light` | リングの状態または変更（`on`、`level`、`tone`、`color`、`sectors`、`cue`、`cue_ms`）。 |
| `POST /api/laser/calibrate?kind=offset\|xtalk\|reset&mm=N` | 平面ターゲット（10〜4000 mm）でレーザー校正。許可時のみ。 |
| `POST /api/protect/ack` | 保持された保護出力を解除。 |
| `rtsp://ADDRESS:554/stream1 + ONVIF` | `stream_user` と `stream_password` でのカメラログイン。パスワードがなければ何も配信しません。 |

パネル API（ログインが必要）:

```text
GET  /api/v1/session status wifi/scan config head head/status users log ota/progress ota/copy ota/check
POST /api/v1/setup login logout users config/export reboot factory-reset time head/measure head/laser/calibrate head/protect/ack ota ota/signature ota/switch ota/copy ota/install ota/check
PUT  /api/v1/config head account
```

## 設定

パネルで編集します。キーは `head.cfg.example` と同じで、そこに全項目があります。

| キー | 初期値 | 意味 |
|---|---|---|
| `name` | `bungard-aux` | ノード名。 |
| `address` | — | 保存されますが適用されません。アドレスはネットワークページ（`ip.*`）で設定します。 |
| `port` | `80` | 保存されますが適用されません。パネルと ONVIF はポート 80（HTTPS は 443）で応答します。 |
| `token` | — | 測定とカメラ閲覧のトークン。 |
| `camera_enabled / camera_model` | `on / auto` | カメラの有効化と機種。 |
| `camera_width x camera_height` | `640 x 480` | 希望する最大サイズ。 |
| `rtsp_enabled / rtsp_port / onvif_enabled` | `on / 554 / on` | 映像サーバー。 |
| `stream_user / stream_password` | `viewer / —` | カメラログイン。 |
| `stream_allow_plain` | `off` | Basic と平文パスワードを許可。 |
| `stream_brake_tries` | `5` | 送信元をロックするまでの失敗回数。 |
| `laser_samples / laser_offset_mm` | `7 / 0` | 1 測定あたりの読み取り数と刃先上のオフセット。 |
| `laser_range_min_mm - laser_range_max_mm` | `20 - 400` | 信頼する距離（mm）。 |
| `laser_sigma_max_mm` | `0.15` | 許容する最大ばらつき（mm）。ノードのセンサーは整数のミリメートルを返すため、1 mm までのばらつきは常に許容され、0.29 mm 未満は報告されません。 |
| `laser_calibration_enabled` | `off` | レーザー校正を許可。 |
| `rpm_pulses_per_rev / rpm_max` | `1 / 65000` | 1 回転のパルス数と警報回転数。 |
| `rpm_input` | `digital` | `digital` または `analog` 入力。 |
| `temp_sensor` | `none` | `none`、`ds18b20`、`ntc`、`mlx90614`。 |
| `temp_warn_c / temp_critical_c / temp_hysteresis_c` | `55 / 70 / 3` | 警告、危険、ヒステリシス（°C）。 |
| `protect_output / protect_latch` | `on / off` | 保護出力と、確認まで開いたままにするか。 |
| `light_level / light_max_level / light_auto_off_s` | `60 / 80 / 600` | 初期の明るさ、上限、自動消灯。 |
| `allow_unsigned_upload` | `off` | 署名なしイメージを受け付ける（作業台のみ）。 |
| `server_update_enabled` | `off` | EH3D-SERVER から送られる更新を受け付けます。 |
| `server_update_key` | - | EH3D-SERVER がこのノード用に作成したキー（16 進 64 文字）。書き込み専用。 |
| `aux_token_in_query` | `off` | アドレス内のアクセストークン（`?token=`）を受け付けます。 |

## 安全と停止時の動作

- 保護出力は起動時とノード非動作時は Low です。停電やクラッシュで停止線が開きます。
- 過回転、危険温度、有効な温度センサーの無応答で開きます。`protect_latch` では確認まで開いたままです。
- `temp_sensor = none` や回転センサーがない場合、その原因は監視されません。
- 校正はすべての読み値を変えるため、管理者が許可するまで無効です。
- カメラは初期状態で Digest 認証を使い、誤ったログインは制限されます。
- **保護出力は補助であり、安全機能ではありません。** 機械のハードウェア停止はそのまま残してください。

## エラーコード

自己診断コード（`selfcheck_codes` に出力。判定は `ok`、`warn`、`fail`）:

| コード | 重大度 | 意味 |
|---|---|---|
| `AUX-C01` | fail | カメラ有効だが起動していない。 |
| `AUX-L01` | info | 起動後レーザーの読み値なし。 |
| `AUX-L02` | fail | レーザーの故障。 |
| `AUX-L03` | warn | 最後の読み値が古すぎる。 |
| `AUX-L04` | warn | 信号が弱いかばらつきが大きい。 |
| `AUX-L05` | info | 校正が許可されている。 |
| `AUX-R01` | warn | 回転パルスにノイズ。 |
| `AUX-R02` | fail | `rpm_max` 超過。 |
| `AUX-R03` | fail | `rpm_start_ms` を超えて回転指令中なのに 0 rpm。運転入力（`spindle_run_gpio`）が必要です。`rpm_require_pulses` では保護出力も開き（`no_pulses`）、指令が外れるまで開いたままです。 |
| `AUX-R04` | fail | 速度計測がオンなのにピンがありません。 |
| `AUX-T01` | fail | 温度センサーが読めない。 |
| `AUX-T02` | warn | スピンドルが温かい。 |
| `AUX-T03` | fail | スピンドルが高温。 |
| `AUX-T04` | warn | センサーが複数あり未選択（`temp_rom`）。 |
| `AUX-P01` | warn | 保護出力が無効。 |
| `AUX-P02` | warn | 保護出力が開いている。 |
| `AUX-P03` | fail | 保護出力がオンなのにピンがありません。 |
| `AUX-S01` | warn | LED リングが見つからない。 |
| `AUX-S02` | warn | トークンなし。 |
| `AUX-S03` | info | パスワードなしで RTSP/ONVIF が有効。 |
| `AUX-U01` | warn | 署名のないアップロードを受け付けます(作業台向けの設定)。 |

リクエストの応答:

| コード | 意味 |
|---|---|
| `too_few / too_noisy / out_of_range / no_readings` | 測定値が使えない（`why`）。 |
| `too_fast / hot / sensor_silent / no_pulses` | 保護出力が開いている理由。 |
| `409 still_active` | 原因がまだ残っている。 |
| `400 bad_request + key` | 指定語が不正。 |
| `503 no camera / no picture / no_light` | カメラまたはリングがない。 |

Web パネルが拒否する場合:

| コード | 意味 |
|---|---|
| `403 outside_network` | 許可されていないネットワークからのリクエストです。 |
| `403 forbidden` | この役割では実行できません。 |
| `429 too_many_attempts` | パスワードの誤りが多すぎます。`wait_s` 秒待ってください。 |
| `403 password_again` | この操作にはパスワードの再入力が必要です。 |
| `403 wrong_password` | 再入力したパスワードが誤っています。 |
| `invalid` | 設定に誤りがあります。`problems` に各項目が示されます。 |
| `422 would_lock_out` | 新しい許可ネットワーク一覧では自分が締め出されます。 |
| `409 not_newer` | イメージが実行中のものより新しくありません。 |
| `wrong_firmware` | 別の基板用のイメージか、基板名のない古いイメージです。 |

## トラブルシューティング

| 症状 | 確認・対処 |
|---|---|
| `AUX-C01` または映像が出ない。 | menuconfig のカメラピン、機種、PSRAM を確認します。 |
| レーザーが読まない。 | I2C ピンを設定し（出荷時未設定）、電源と `laser_enabled` を確認します。 |
| 保護出力が開いたまま。 | `protect_reason` と `protect_latched` を読み、原因を除いて確認操作をします。 |
| RTSP がプレーヤーを拒否する。 | `stream_password` を設定し、Digest 対応プレーヤーを使い、`admin_sources` を確認します。 |
| 測定が `too_noisy` で拒否される。 | センサーを清掃し、平らなつや消しターゲットを使い、取り付けを確認します。 |
| プログラムに 403 や 429 が返る。 | 送信元が `admin_sources` 外か制限中です。待ってください。 |

## 制限事項

- レーザー点は 1 つ。傾きには複数回の測定が必要です。
- ノードは映像を録画しません。
- ノードは停止線を開くだけで、機械を止めるのは制御ユニットです。
- 信頼できる工房内ネットワーク限定。

## 実機で未確認

カメラ、レーザー、温度・回転センサー、LED リング、保護出力、Ethernet、Wi-Fi、Web パネル、更新: どれも基板上で動かしたことはありません。パネルは模擬ノードに対してブラウザで操作しただけです。

最初の基板では HARDWARE_CHECKLIST.md に従ってください。
