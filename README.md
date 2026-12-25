# COMTOOL · STM32 多总线调试终端

**STM32F407ZG · FreeRTOS · LVGL 8.3.11 · 480 × 320**

[English](README.en.md) · [硬件验收](docs/VALIDATION.md) · [维护指南](CONTRIBUTING.md) · [版本记录](CHANGELOG.md) · [第三方许可](THIRD_PARTY.md)

COMTOOL is a touchscreen bus terminal for UART, SPI, I²C and classic CAN. You can test the firmware's request handling and render its Chinese interface on a PC without a board. Physical bus validation is pending. [English quick start](README.en.md)

在同一块触摸屏上配置通信参数、发送数据、装载应答和查看日志。项目源于毕业设计，适合用来研究一个嵌入式调试工具如何处理异步收发、切页和错误回报。

| UART 发送 | CAN 配置 |
| --- | --- |
| ![UART 十六进制发送](docs/images/ui-send.png) | ![CAN 回环与远程帧](docs/images/ui-can-config.png) |

两张图均来自 PC 上运行的真实 LVGL 界面，收发服务由测试程序模拟。当前版本处于开发阶段，实机记录见[验收清单](docs/VALIDATION.md)。原创代码的开源许可仍待确认，第三方材料保留各自的许可和版权声明。

## 在 Windows 上试用

**免编译体验** · 登录 GitHub 后，在 [Host tests](https://github.com/ElegantJ/COMTOOL-STM32/actions/workflows/host.yml) 选择一次成功的 main 分支构建，从 Artifacts 下载 `COMTOOL-Simulator-Windows-x64.zip`，解压并打开 `COMTOOL-Simulator.exe`。预览程序未签名，构建产物保留 30 天。也可以从源码构建。

准备 Python 3.12 和 MinGW-w64 GCC，将两者加入 PATH。从仓库根目录运行：

```powershell
python tools/simulator.py
```

首次运行会编译 LVGL。也可直接打开生成的 `build-check/ui-host/COMTOOL-Simulator.exe`。模拟器使用固件的实际界面，鼠标左键代表触摸，不打开串口，也不会烧录。

1. 保持 UART 页，点击底部「配置」，再点「应用配置」。
2. 等待就绪，回到「发送」，保留默认的 `AA 55 01 00 02 0D 0A`，点「发送一次」。
3. 打开「监视」，应看到同一串字节的 TX 和 RX。点击记录可查看详情。

| 虚拟总线 | 模拟器行为 |
| --- | --- |
| UART / SPI | 主动发送时回显。支持配置和装载应答，未模拟外部主机触发 |
| I²C | 写入显示有效载荷，读取从 `A0` 开始的递增字节 |
| CAN | 回环或静默回环产生 RX，正常模式只记 TX，静默模式禁发 |

所有结果均由虚拟对端生成。窗口内的硬件状态提示沿用固件文案。模拟器不能检验 DMA、物理时序、仲裁或真实 ACK。

## 自动化测试

在同一目录执行：

```powershell
python tools/run_tests.py
python tools/generate_ui_font.py --check
python -m pip install Pillow
python tools/test_ui.py
python tools/simulator.py --test
```

前两条命令只依赖 Python 标准库和 GCC。第一条应输出 `log`、`service`、`uart`、`can`、`spi`、`i2c` 六个 PASS，第二条检查 UI 字形清单。界面测试把 PNG 写入 `build-check/ui-host/`。最后一条自动执行上面的 UART 操作并检查收发记录。

**可以先看一个容易出错的场景。** 在 CAN 页面提交配置，随即切换到 UART。稍后到达的确认应只更新 CAN 的状态。[界面测试](tests/test_ui.c)检查这个行为，[服务测试](tests/test_service.c)则让两个总线以不同顺序消费请求，验证数据复制和路由。欢迎按[贡献指南](CONTRIBUTING.md)补充新的复现用例。

## 使用入口

- [USB / CH340C 调试日志](docs/DEBUG_LOG.md)：115200 8N1、USART1 日志与 USART2 业务分工、等级设置及原理图接线核对。
- [中文 UI 使用与迁移说明](docs/UI_MIGRATION.md)：四协议发送/应答、配置、LVGL 中文字库、资源占用及渲染图。
- [架构说明](docs/ARCHITECTURE.md)：模块职责、任务与中断、接口和内存预算。
- [检查结果与待审核方案](docs/REVIEW.md)：已经修复的问题、保留的兼容行为、需要审核的协议及时序升级。
- [CAN 使用与实机验收](docs/VALIDATION.md)：回环、双节点通信及其他总线的回归步骤。

## 构建 STM32 固件

在主工程目录执行：

```powershell
python tools/build_check.py --toolchain "C:\Keil_v5\ARM\ARMCC\bin"
```

请将示例路径换为本机 ARM Compiler 5 中包含 armcc、armasm、armlink、fromelf 的目录。也可用 Keil 打开 `MDK-ARM/COMTOOL.uvprojx`。主机测试与固件构建均不需要配套从机工程 `../COM_salve`。

可设置环境变量 `ARMCC_BIN` 代替路径参数。固件、链接映射和完整日志输出到 `build-check/`，包括 `COMTOOL.hex`、`COMTOOL.axf`、`COMTOOL.map`、`build.log`。脚本只构建，不连接调试器、不烧录。

**上板前**请先核对 [CH340C 接线疑点](docs/DEBUG_LOG.md)。USART1 用于调试日志，USART2 用于业务数据。Board1 原理图中 CAN 使用 PA11/PA12、TJA1050 和板载 120 Ω 终端。主机测试使用 HAL/RTOS 替身，无法验证电气连接、时序、收发器或并发负载。

**CubeMX** 原始配置缺少 USART2 和部分中断设置，未随本仓库发布。CAN 由 `BSP_CAN` 初始化。如需再生成工程，请参照[合并清单](docs/ARCHITECTURE.md)。
