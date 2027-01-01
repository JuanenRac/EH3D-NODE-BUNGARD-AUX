# EH3D-NODE-BUNGARD-AUX: 接线与烧录指南

[English](WIRING_AND_FLASHING.md) · [Español](WIRING_AND_FLASHING_spa.md) · [Deutsch](WIRING_AND_FLASHING_deu.md) · [Français](WIRING_AND_FLASHING_fra.md) · [Italiano](WIRING_AND_FLASHING_ita.md) · [日本語](WIRING_AND_FLASHING_jpn.md) · **中文** · [Português](WIRING_AND_FLASHING_por.md)

[用户手册](USER_MANUAL_zho.md)

> **这里描述的内容从未在任何电路板、模组或机器上试过。** 所有信息都来自源代码、其配置和已发布的文件。请用你的电路板原理图和万用表核对每个引脚，取下刀具，并把手放在电源总开关旁。以上任何内容都不是安全系统。

*本译文未经母语者审校，以英文页面为准。*

本节点安装在钻头部件上：摄像头、激光测距传感器、主轴转速与温度、保护输出。

## 1. 所需物品

- 一块 ESP32-S3 板：**s3-eth**（Waveshare ESP32-S3-ETH，W5500，有线）或 **s3-wifi**（ESP32-S3-WROOM-1 N16R8，仅 Wi-Fi）。16 MB flash，八线 PSRAM。每个镜像只适用于一种板。
- 一根 USB 数据线和一台装有 Python 的电脑。
- OV2640 或 OV5640 摄像头；可选 VL53L1X 激光、主轴转速传感器、温度传感器、八颗 WS2812 灯环，以及保护输出用的继电器或光耦。

## 2. 电路板与供电

通过 USB-C 或 5 V 引脚供电；带 PoE 部件的以太网板也可用 PoE。切勿同时使用 PoE 和 5 V。

编译中的摄像头和 W5500 引脚是 Waveshare ESP32-S3-ETH 的引脚。`s3-wifi` 镜像使用相同的摄像头引脚：在该板上需自行接线并逐一核对（GPIO 48 同时驱动板载 LED）。

## 3. 接线：输入与输出

**已发布的镜像没有为激光、转速传感器、温度传感器、保护输出和灯环分配引脚（全部为 `-1`）。** 用发布文件只能使网络、面板和摄像头工作。其余功能需从源码编译并设置引脚（见烧录一节）。

| 部件 | GPIO |
|---|---|
| W5500 (s3-eth) | MOSI 11, MISO 12, SCLK 13, CS 14, INT 10, RST 9 |
| 摄像头 | XCLK 3, SIOD 48, SIOC 47, VSYNC 1, HREF 2, PCLK 39, D0-D7 41 45 46 42 40 38 15 18 |

| 部件 | 编译配置（全部为 -1） | 说明 |
|---|---|---|
| 激光（VL53L1X） | AUX_I2C_SDA, AUX_I2C_SCL | 3.3 V |
| 主轴转速传感器 | AUX_RPM_GPIO / AUX_RPM_ANALOG_GPIO | 3.3 V; ADC1: GPIO 1-10 |
| DS18B20 | AUX_ONEWIRE_GPIO | 4.7 kΩ → 3.3 V |
| NTC | AUX_NTC_GPIO | ADC |
| MLX90614 | AUX_I2C_SDA, AUX_I2C_SCL | I2C |
| 保护输出 | AUX_PROTECT_GPIO | 高电平 = 允许运转；继电器或光耦 |
| LED 灯环 | AUX_LIGHT_GPIO | 5 V, 330 Ω, 470 µF |

## 4. 物理急停

- **本节点没有停止输入。** 机器的硬件急停保持原样。
- 保护输出仅在主轴允许运转时为高电平，启动时及节点未运行时为低电平。请通过断电即自行断开的继电器或光耦串入停止回路。
- 它只是辅助，不是安全功能。

## 5. 烧录固件

以下命令使用 `s3-eth` 文件。Wi-Fi 板请把 `s3-eth` 换成 `s3-wifi`。

从[最新版本](https://github.com/JuanenRac/EH3D-NODE-BUNGARD-AUX/releases/latest)下载 `eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin` 和 `eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin.sha256` 到同一文件夹（撰写时为 0.2.0，请使用最新的文件名）。

在 PowerShell 中校验下载。两个值必须一致，否则不要使用该文件。

```powershell
(Get-FileHash .\eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin -Algorithm SHA256).Hash.ToLower()
Get-Content .\eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin.sha256
```

安装 esptool，用 USB 数据线连接电路板，在设备管理器中找到端口（`COM5` 仅为示例）。如果端口未出现，按住 BOOT，按一下 RESET，再松开 BOOT。写入前 `flash_id` 必须有响应。

```powershell
py -m pip install esptool
py -m esptool --chip esp32s3 -p COM5 flash_id
py -m esptool --chip esp32s3 -p COM5 write_flash 0x0 eh3d-node-bungard-aux-0.2.0-s3-eth-complete.bin
```

`-complete.bin` 写入地址 `0x0`，**会覆盖已保存的设置和用户**。`-app.bin` 仅用于节点运行后在面板的固件页面升级。

`.sig` 文件是固件在自身升级时校验的签名；用数据线烧录不会校验它们，因此请核对 SHA-256。

要使用传感器和输出，请在仓库副本中用 ESP-IDF 5.5.5 编译，在菜单 `EH3D Bungard AUX` 中设置引脚后烧录（会替换发布的镜像）：

```powershell
idf.py -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.board.s3-eth" set-target esp32s3
idf.py menuconfig
idf.py -p COM5 build flash
```

### 没有电路板标记的镜像，以及用数据线恢复

从 0.1.8 之后的版本起，节点会拒绝所有未标明电路板的固件镜像（`wrong_firmware`）：从面板发送的文件、GitHub 发布版本、EH3D-SERVER 发送的镜像，以及启动另一个分区。**已经发布的镜像（0.1.8 及之前）没有标记，会被拒绝**，因此装有新固件的节点无法从面板退回到它们。仍在运行旧固件的节点可以照常更新到新固件。

要换回旧镜像，或恢复无法通过网络更新的节点，请使用数据线：用上面的命令（`write_flash 0x0`）写入对应电路板的 `-complete.bin`。数据线方式不检查标记。它会覆盖已保存的设置和用户，如果节点还能响应，请先导出设置。尚未在实际电路板上试过。

## 6. 首次启动

日志和设置码从芯片的**原生 USB 口**（GPIO 19/20）输出，115200 波特，任意串口监视器即可。有两个 USB 插座的板请使用原生口，而不是 USB 转串口那个。

1. 打开串口监视器并复位电路板。在没有用户之前，设置码每 15 秒打印一次。
2. 连接 Wi-Fi 网络 `EH3D-SETUP-xxxxxx`，密码就是该设置码。
3. 打开 `http://192.168.4.1/`，输入设置码并创建管理员。
4. 选择接入方式（网线或要加入的 Wi-Fi）和节点名称。
5. 在刀头页面设置访问令牌（8 到 64 个字符）、摄像头的 `stream_password` 以及已安装的传感器。

上电后 30 秒内按住 BOOT 8 秒会清除设置和用户。

## 7. 如何检查

- 串口日志显示 `EH3D-NODE-BUNGARD-AUX` 和版本号。
- `http://地址/api/status` 无需令牌即可响应：读数以及带代码的自检结论。
- `/stream` 显示摄像头画面（需令牌）；设置 `stream_password` 后才有 RTSP 和 ONVIF。
- 保护输出接线后：用万用表确认节点断电时为低电平。
- 在电脑上运行只读自检：

```powershell
python tools/selftest.py --host NODE --token TOKEN --user admin --password PASS
```

## 8. 尚不清楚的内容

- 实际电路板上传感器和输出用哪些引脚：尚未选定。
- 传感器驱动从未运行过，也从未测量过。
- 在钻头部件上的安装方式，以及摄像头和 LED 所需电流。
