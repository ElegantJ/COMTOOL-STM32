![COMTOOL · STM32 多总线触屏调试终端，UART、SPI、I²C 与经典 CAN](docs/brand/banner.png)

<p align="center">
  <a href="README.en.md">English</a>　·　
  <a href="https://github.com/ElegantJ/COMTOOL-STM32/releases/download/v0.1.0-alpha.1/COMTOOL-Simulator-Windows-x64.zip"><strong>下载 Windows 模拟器</strong></a>　·　
  <a href="https://github.com/ElegantJ/COMTOOL-STM32/releases/tag/v0.1.0-alpha.1">版本说明</a>　·　
  <a href="docs/UI_MIGRATION.md">使用手册</a>　·　
  <a href="CONTRIBUTING.md">参与贡献</a>
</p>

**COMTOOL 是一台基于 STM32F407ZG 的多总线调试终端。** 在同一块 480 × 320 触摸屏上配置参数、发送十六进制或 ASCII 数据、装载应答、查看收发记录。没有开发板也可以在 Windows 上运行同一套 LVGL 界面。

维护者已在实机上验证当前固件，通信正常。[查看验证范围](docs/VALIDATION.md) · [自动化测试](https://github.com/ElegantJ/COMTOOL-STM32/actions/workflows/host.yml) · [MIT 许可证](LICENSE)

## 先试一次 UART 收发

[下载 Windows x64 压缩包](https://github.com/ElegantJ/COMTOOL-STM32/releases/download/v0.1.0-alpha.1/COMTOOL-Simulator-Windows-x64.zip)，解压后运行 `COMTOOL-Simulator.exe`。无需安装 Python 或 Keil。鼠标左键模拟触摸，程序不会打开真实串口。

![UART 演示，应用 115200 8N1 配置，发送数据，核对 TX 和 RX，打开接收详情](docs/media/uart-demo.gif)

[观看高清 MP4](https://github.com/ElegantJ/COMTOOL-STM32/raw/refs/heads/main/docs/media/uart-demo.mp4) · 19 秒 · 中文界面，双语步骤 · 画面采自模拟器，收发来自虚拟对端

1. 在 **UART → 配置** 保留默认的 `115200 / 8N1`，点击 **应用配置**。
2. 等待显示「就绪」，进入 **发送**，保留 `AA 55 01 00 02 0D 0A`，点击 **发送一次**。
3. 打开 **监视**。绿色 TX 和蓝色 RX 应各有 7 字节。点击 RX 行，确认详情中的端口为 USART2，数据与发送内容一致。

<details>
<summary>校验下载文件</summary>

预览程序未签名。在下载目录运行以下命令，并与[同一版本的 SHA256SUMS.txt](https://github.com/ElegantJ/COMTOOL-STM32/releases/download/v0.1.0-alpha.1/SHA256SUMS.txt) 对照。

```powershell
Get-FileHash .\COMTOOL-Simulator-Windows-x64.zip -Algorithm SHA256
```

</details>

## 四种接口能做什么

| 接口 | 终端固件 | Windows 模拟器 |
| --- | --- | --- |
| UART | USART2，8 位数据，单次最多 64 B，可用 LF 触发应答 | 主动发送时原样回显 |
| SPI | 主机或从机，Mode 0–3，单次最多 32 B | 主机发送时回显 |
| I²C | 7 位地址，100 kHz，主机读 1–20 B、写最多 62 B | 写入显示有效载荷，读操作从 `A0` 开始递增 |
| 经典 CAN | 标准帧或扩展帧，数据帧或远程帧，50–1000 kbit/s 六档 | 回环时产生 RX，正常模式只记 TX，静默模式禁发 |

模拟器支持装载应答，尚未模拟外部主机发起请求。仲裁、真实 ACK、DMA 时序和电气特性需用实物验证。更多操作见[参数、应答与监视说明](docs/UI_MIGRATION.md)。

## 在开发板上运行

使用 Keil 打开 [COMTOOL.uvprojx](MDK-ARM/COMTOOL.uvprojx)，或在仓库根目录指定本机 **ARM Compiler 5** 的工具目录。

```powershell
python tools/build_check.py --toolchain "C:\Keil_v5\ARM\ARMCC\bin"
```

也可设置 `ARMCC_BIN`。脚本将 HEX、AXF、映射文件和构建日志写入 `build-check/`，不会自动烧录。

> **接线前请核对板卡版本。** USART2（PA2/PA3）用于业务数据，USART1（115200 8N1）用于调试日志。请核对 [CH340C 的 TX/RX 网络](docs/DEBUG_LOG.md)。原型板 CAN 使用 PA11/PA12、TJA1050 和板载 120 Ω 终端，接入外部节点前请检查[总线终端配置](docs/VALIDATION.md)。

## 从源码运行和测试

在 Windows 上准备 Python 3.12 和 MinGW-w64 GCC，确保 `python`、`gcc` 在 PATH 中。从仓库根目录运行 `python tools/simulator.py` 即可启动模拟器。首次运行会编译 LVGL。

| 检查 | 命令 |
| --- | --- |
| Keil 文件路径和文档链接 | `python tools/check_project.py` |
| 日志、通信服务及四种驱动 | `python tools/run_tests.py` |
| 中文字形覆盖 | `python tools/generate_ui_font.py --check` |
| 界面交互、切页和渲染 | 安装 `python -m pip install Pillow` 后运行 `python tools/test_ui.py` |
| 四条虚拟总线的配置、发送和监视 | `python tools/simulator.py --test` |

界面测试会在 `build-check/ui-host/` 生成 PNG。主机测试和固件构建均可独立运行，无需配套从机。

## 读懂一次异步请求

如果提交 CAN 配置后马上切回 UART，迟到的确认应该更新哪个页面？[界面](Core/UI/COM_UI.c)按总线保存请求编号，[通信服务](Core/APP/com_service.c)复制请求并交给各自的 FreeRTOS 任务。确认返回时，界面按总线和编号取回结果。可从[切页测试](tests/test_ui.c)和[队列顺序测试](tests/test_service.c)复现这个过程。

- [架构、任务与内存](docs/ARCHITECTURE.md) · 原始 CubeMX 配置缺少手工扩展，重新生成前请阅读合并清单。
- [实机验证和复测步骤](docs/VALIDATION.md) · [已知限制与改进计划](docs/REVIEW.md) · [更新记录](CHANGELOG.md)
- [反馈问题](https://github.com/ElegantJ/COMTOOL-STM32/issues/new?template=reproduction.md) · 请注明固件版本、实机或模拟器、通信参数及脱敏后的最短复现步骤。

## 许可与项目素材

原创代码采用 [MIT 许可证](LICENSE)，依赖库、字体和厂商代码保留[各自的许可](THIRD_PARTY.md)。[项目标识与横幅](docs/brand/README.md)提供矢量源文件。横幅中的板卡是示意图，屏幕内容来自实际 LVGL 渲染。
