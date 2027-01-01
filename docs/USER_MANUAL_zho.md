# EH3D-NODE-BUNGARD-AUX: 用户手册

[English](USER_MANUAL.md) · [Español](USER_MANUAL_spa.md) · [Deutsch](USER_MANUAL_deu.md) · [Français](USER_MANUAL_fra.md) · [Italiano](USER_MANUAL_ita.md) · [日本語](USER_MANUAL_jpn.md) · **中文** · [Português](USER_MANUAL_por.md)

**[接线与烧录指南](WIRING_AND_FLASHING_zho.md)**

装在 Bungard CCD 钻机机头上的 ESP32-S3 固件：用激光测距传感器测量台面高度，通过摄像头（MJPEG、RTSP、ONVIF）和 LED 环显示工作情况，读取主轴转速和温度，并在主轴不应运转时断开保护输出。

现状：规则已在电脑上测试，固件可编译。**从未写入或在电路板上运行；从未做过一次测量。**

## 接线

**下列引脚和连接均为代码中定义的值。没有任何一项在真实电路板上核对过：请视为未确认，并对照电路板原理图用万用表核实。**

摄像头和 W5500 的默认值取自 Waveshare ESP32-S3-ETH。所有传感器和输出引脚在面板（主轴头页面的“主轴头引脚”）中设置之前均为 `-1`（未接）；引脚保存在节点中，更新后保留，重启后生效。自行编译的镜像可以从 `idf.py menuconfig`（菜单 `EH3D Bungard AUX`）中的引脚开始。

| 部件 | 连接 | 含义 |
|---|---|---|
| 有线网络 | W5500 SPI: MOSI 11, MISO 12, SCLK 13, CS 14, INT 10, RST 9 | 仅 `s3-eth`；`s3-wifi` 用 Wi-Fi。 |
| 摄像头 | XCLK 3, SDA 48, SCL 47, VSYNC 1, HREF 2, PCLK 39, D0-D7 41 45 46 42 40 38 15 18 | OV2640 或 OV5640（大尺寸需要 PSRAM）。 |
| 激光 | I2C: AUX_I2C_SDA, AUX_I2C_SCL = -1 | VL53L1X。该板上摄像头占用 GPIO 41、42，因此 I2C 引脚未设置。 |
| 转速传感器 | AUX_RPM_GPIO / AUX_RPM_ANALOG_GPIO = -1 | 霍尔传感器或开槽盘。 |
| 温度 | AUX_ONEWIRE_GPIO / AUX_NTC_GPIO / I2C = -1 | DS18B20、NTC 分压或 MLX90614。 |
| 保护输出 | AUX_PROTECT_GPIO = -1 | 仅当主轴允许运转时为高。经断电即断开的继电器或光耦接入停机线。 |
| LED 环 | AUX_LIGHT_GPIO = -1 | 一根数据线上的八颗 WS2812。 |

## 首次设置

1. 从发布版获取对应电路板（`s3-eth` 或 `s3-wifi`）的镜像，或用 ESP-IDF 5.5.5 自行编译。`-complete.bin` 通过线缆写到地址 0；`-app.bin` 供面板升级。目前还没有任何镜像写入过电路板。
2. 若自行编译镜像，请先在 menuconfig 中设置电路板引脚。
3. 在“机头”页设置访问令牌（8 到 64 个字符）、摄像头的 `stream_password` 以及已安装的传感器。
4. 没有用户的节点会开启 Wi-Fi 网络 `EH3D-SETUP-xxxxxx`。其密码就是设置码，只显示在 USB 控制台上（每 15 秒重复一次）。
5. 连接该网络，打开 `http://192.168.4.1/`，输入设置码并创建管理员。
6. 设置联网方式（网线或要加入的 Wi-Fi）和节点名称。

上电后 30 秒内按住 BOOT 键 8 秒会清除设置和用户。

## 网页面板

端口 80 为 HTTP，443 为 HTTPS，证书由节点自行生成（模式 `http`、`both`、`https`，默认 `both`）。支持八种语言。角色：管理员（全部）和查看者（只读）。错误密码会被减速，来自未允许网络（`admin_sources`）的请求会被拒绝。在 `https` 模式下，明文 HTTP 只做重定向：任何需要令牌或密钥的路由都不会通过它应答；如果 HTTPS 服务器无法启动，面板保留在 HTTP 上以便修复，但供程序使用的路由保持关闭。只会 HTTP 的程序（包括 EH3D-SERVER）无法再读取状态和测量值。ONVIF 和快照以使用节点自身证书的 `https://` 公布，许多播放器会拒绝该证书。需要这些功能请使用 `both`。RTSP 视频不是 HTTP，不受影响。Web 模式和 `admin_sources` 在面板中没有输入项，只能通过 API 修改。

| 页面 | 含义 |
|---|---|
| Summary / Overview | 摄像头、激光、转速、温度、保护输出和自检的实时状态。 |
| Head | 摄像头、视频流、激光、主轴、灯光和保护的全部设置；测量、激光校准、确认保护输出。 |
| Network / Wi-Fi | 有线或 Wi-Fi、DHCP 或固定地址、主机名、接入点、备用网络。 |
| Users | 创建、修改、删除用户和角色；修改自己的密码（8 到 64 个字符）。 |
| Firmware / Update | 两个固件分区；上传镜像、从 GitHub 发布版安装、切换或复制分区。 |
| Log | 节点日志。 |
| System | 重启、恢复出厂、定时重启、时区与 NTP、导出和导入设置（导出文件含密钥类信息，请妥善保管）。主轴旋转或保护输出锁定期间，任何由人发起的重启（重启、恢复出厂、切换槽位、上传固件或从 GitHub 安装）都会被拒绝；定期重启会等待。 |
| Help / About | 每个页面一个帮助主题。 |

**部分操作需要再次输入密码。** 仅凭已打开的会话不能：创建用户、修改任何密码（包括自己的）、将某人设为管理员、恢复节点出厂设置，也不能进行以下更改：`protect_output`、`protect_latch`、`temp_sensor`、`temp_rom`、`temp_critical_c`、`temp_stale_ms`、`temp_warn_c`、`temp_hysteresis_c`、`ntc_*`、`rpm_enabled`、`rpm_max`、`rpm_pulses_per_rev`、`rpm_stale_ms`、`rpm_hysteresis`、`rpm_require_pulses`、`rpm_start_ms`、`spindle_run_*`、`rpm_input`、`rpm_edge`、`rpm_auto_threshold`、`rpm_threshold_*`、`stream_brake_*` 的更改，或开启 `stream_allow_plain`、`laser_calibration_enabled`、`allow_unsigned_upload`。节点会要求当前登录者的密码，并由节点自己校验（请求正文中的 `password_again`；修改自己的密码时为 `current`）。错误密码与登录共用同一次数限制，密码从不保存或记录。导出设置（文件包含机密信息；`POST /api/v1/config/export`）、删除用户、修改访问令牌（`token`, `stream_user`, `stream_password`）以及修改网络设置（`uplink`, `ip.*`, `ap.*`, `sta.*`, `node.id`, `node.hostname`, `web.*`, `address`, `port`, `rtsp_port`, `rtsp_enabled`, `onvif_enabled`）时同样需要密码。其他设置和收回权限仍照常进行。开启 `server_update_enabled` 或 `aux_token_in_query`、修改 `server_update_key` 时也需要输入密码。

## 接口

`/api/status` 始终应答。其他请求需以 `Authorization: Bearer` 提供令牌（仅在开启 `aux_token_in_query` 时读取 `?token=`，出厂时关闭：地址可能进入日志）。详见 CONTRACT.md。

**EH3D-SERVER 发送的更新**（出厂时关闭）：`GET /api/v1/server-update` 和 `POST /api/v1/server-update/image`，无需登录。每个请求都带有用本节点密钥和一次性随机数生成的证明。镜像只有带发布版本签名、适用于本板且版本更新时才会安装，主轴转动或保护输出被保持时会拒绝。在 `https` 模式下，这两个路由只通过 HTTPS 应答：请在 EH3D-SERVER 中以 `https` 方案登记节点，并确认其证书指纹。仅在计算机上测试过。

| 请求 | 含义 |
|---|---|
| `GET /api/status` | 全部读数和自检。 |
| `POST /api/measure?samples=N` | 台面高度：多次读数的中位数。 |
| `GET /stream` | MJPEG，直到查看端关闭。 |
| `GET /api/snapshot` | 一张 JPEG。 |
| `GET\|POST /api/light` | 读取或改变灯环（`on`、`level`、`tone`、`color`、`sectors`、`cue`、`cue_ms`）。 |
| `POST /api/laser/calibrate?kind=offset\|xtalk\|reset&mm=N` | 对平面靶（10 到 4000 mm）校准激光；需允许。 |
| `POST /api/protect/ack` | 解除锁定的保护输出。 |
| `rtsp://ADDRESS:554/stream1 + ONVIF` | 用 `stream_user` 和 `stream_password` 登录摄像头；无密码则不提供任何内容。 |

面板 API（需登录）：

```text
GET  /api/v1/session status wifi/scan config head head/status users log ota/progress ota/copy ota/check
POST /api/v1/setup login logout users config/export reboot factory-reset time head/measure head/laser/calibrate head/protect/ack ota ota/signature ota/switch ota/copy ota/install ota/check
PUT  /api/v1/config head account
```

## 设置

在面板中编辑；键与 `head.cfg.example` 一致，该文件列出全部。

| 键 | 默认值 | 含义 |
|---|---|---|
| `name` | `bungard-aux` | 节点名称。 |
| `address` | — | 会保存但不生效：地址在“网络”页面设置（`ip.*`）。 |
| `port` | `80` | 会保存但不生效：面板和 ONVIF 在端口 80（HTTPS 为 443）应答。 |
| `token` | — | 测量和看摄像头用的令牌。 |
| `camera_enabled / camera_model` | `on / auto` | 摄像头开关与型号。 |
| `camera_width x camera_height` | `640 x 480` | 期望的最大尺寸。 |
| `rtsp_enabled / rtsp_port / onvif_enabled` | `on / 554 / on` | 视频服务。 |
| `stream_user / stream_password` | `viewer / —` | 摄像头登录。 |
| `stream_allow_plain` | `off` | 允许 Basic 和明文密码。 |
| `stream_brake_tries` | `5` | 锁定来源前允许的错误次数。 |
| `laser_samples / laser_offset_mm` | `7 / 0` | 每次测量的读数和相对刀尖的偏移。 |
| `laser_range_min_mm - laser_range_max_mm` | `20 - 400` | 可信距离（mm）。 |
| `laser_sigma_max_mm` | `0.15` | 允许的最大离散度（mm）。节点的传感器给出整数毫米，因此 1 mm 以内的离散度总是接受，且不会报告小于 0.29 mm 的值。 |
| `laser_calibration_enabled` | `off` | 允许激光校准。 |
| `rpm_pulses_per_rev / rpm_max` | `1 / 65000` | 每转脉冲数和报警转速。 |
| `rpm_input` | `digital` | `digital` 或 `analog` 输入。 |
| `temp_sensor` | `none` | `none`、`ds18b20`、`ntc` 或 `mlx90614`。 |
| `temp_warn_c / temp_critical_c / temp_hysteresis_c` | `55 / 70 / 3` | 警告、临界、回差（°C）。 |
| `protect_output / protect_latch` | `on / off` | 保护输出及是否保持断开直到确认。 |
| `light_level / light_max_level / light_auto_off_s` | `60 / 80 / 600` | 初始亮度、上限、自动关闭时间。 |
| `allow_unsigned_upload` | `off` | 接受未签名镜像（仅台架）。 |
| `server_update_enabled` | `off` | 接受 EH3D-SERVER 发送的更新。 |
| `server_update_key` | - | EH3D-SERVER 为本节点生成的密钥，64 个十六进制字符；只写。 |
| `aux_token_in_query` | `off` | 接受地址中的访问令牌（`?token=`）。 |

## 安全与停机行为

- 保护输出在启动时及节点未运行时为低；断电或崩溃会断开停机线。
- 超速、临界温度或已启用的温度传感器无读数时断开。启用 `protect_latch` 后保持断开直到确认。
- `temp_sensor = none` 或无转速传感器时，相应原因不受监控。
- 校准会改变所有读数，管理员允许前保持关闭。
- 摄像头默认用 Digest；错误登录会被限制。
- **保护输出只是辅助，不是安全功能。**请保留机器原有的硬件急停。

## 错误代码

自检代码（见 `selfcheck_codes`；结论为 `ok`、`warn` 或 `fail`）：

| 代码 | 级别 | 含义 |
|---|---|---|
| `AUX-C01` | fail | 摄像头已启用但未启动。 |
| `AUX-L01` | info | 启动后无激光读数。 |
| `AUX-L02` | fail | 激光故障。 |
| `AUX-L03` | warn | 最后读数过旧。 |
| `AUX-L04` | warn | 信号弱或离散度大。 |
| `AUX-L05` | info | 已允许校准。 |
| `AUX-R01` | warn | 转速脉冲有噪声。 |
| `AUX-R02` | fail | 超过 `rpm_max`。 |
| `AUX-R03` | fail | 下令旋转超过 `rpm_start_ms` 但读数为 0 rpm。需要运行输入（`spindle_run_gpio`）；启用 `rpm_require_pulses` 时保护输出也会断开（`no_pulses`），并保持断开直到指令撤销。 |
| `AUX-R04` | fail | 转速测量已开启但没有引脚。 |
| `AUX-T01` | fail | 温度传感器无读数。 |
| `AUX-T02` | warn | 主轴偏热。 |
| `AUX-T03` | fail | 主轴过热。 |
| `AUX-T04` | warn | 多个传感器但未选定（`temp_rom`）。 |
| `AUX-P01` | warn | 保护输出被关闭。 |
| `AUX-P02` | warn | 保护输出已断开。 |
| `AUX-P03` | fail | 保护输出已开启但没有引脚。 |
| `AUX-S01` | warn | 未找到 LED 环。 |
| `AUX-S02` | warn | 无令牌。 |
| `AUX-S03` | info | RTSP/ONVIF 开启但无密码。 |
| `AUX-U01` | warn | 接受无签名的上传(台架设置)。 |

请求的应答：

| 代码 | 含义 |
|---|---|
| `too_few / too_noisy / out_of_range / no_readings` | 测量不可用（`why`）。 |
| `too_fast / hot / sensor_silent / no_pulses` | 保护输出断开的原因。 |
| `409 still_active` | 原因仍然存在。 |
| `400 bad_request + key` | 某个参数不合法。 |
| `503 no camera / no picture / no_light` | 摄像头或灯环不存在。 |

网页面板的拒绝原因：

| 代码 | 含义 |
|---|---|
| `403 outside_network` | 请求来自未允许的网络。 |
| `403 forbidden` | 当前角色无权执行。 |
| `429 too_many_attempts` | 错误密码过多；请等待 `wait_s` 秒。 |
| `403 password_again` | 此操作需要再次输入密码。 |
| `403 wrong_password` | 再次输入的密码错误。 |
| `invalid` | 某项设置有误；`problems` 列出各字段。 |
| `422 would_lock_out` | 新的允许网络列表会把你自己挡在外面。 |
| `409 not_newer` | 镜像版本不比当前运行的新。 |
| `wrong_firmware` | 镜像属于其他电路板，或未标明电路板（旧镜像）。 |

## 故障排除

| 现象 | 检查或处理 |
|---|---|
| `AUX-C01` 或没有画面。 | 检查 menuconfig 中的摄像头引脚、型号和 PSRAM。 |
| 激光从无读数。 | 设置 I2C 引脚（出厂未设），检查供电和 `laser_enabled`。 |
| 保护输出一直断开。 | 查看 `protect_reason` 和 `protect_latched`；排除原因后确认。 |
| RTSP 拒绝播放器。 | 设置 `stream_password`；播放器须用 Digest；检查 `admin_sources`。 |
| 测量因 `too_noisy` 被拒。 | 清洁传感器，用平整哑光靶面，检查安装。 |
| 程序收到 403 或 429。 | 来源不在 `admin_sources` 或被限制：请等待。 |

## 限制

- 只有一个激光点：倾斜需多次测量。
- 节点不录像。
- 节点只断开停机线；由控制单元停机。
- 仅限可信车间网络。

## 未在硬件上验证

摄像头、激光、温度与转速传感器、灯环、保护输出、以太网、Wi-Fi、面板和升级：均未在电路板上运行过。面板仅在浏览器中对模拟节点操作过。

第一块电路板请按 HARDWARE_CHECKLIST.md 执行。
