# COMTOOL · STM32 touchscreen bus terminal

[中文说明](README.md) · [Contributing](CONTRIBUTING.md) · [Hardware checklist (Chinese)](docs/VALIDATION.md)

COMTOOL started as a graduation project for the STM32F407ZG. Its 480 × 320 Chinese interface lets you configure UART, SPI, I²C and classic CAN, send frames and inspect recent traffic. FreeRTOS runs a worker for each bus. The LVGL task can change screens while a transaction is still pending.

| Send bytes over UART | Configure a CAN remote frame |
| --- | --- |
| ![UART send screen](docs/images/ui-send.png) | ![CAN configuration](docs/images/ui-can-config.png) |

These are host renders of the firmware UI with simulated communication. The current firmware still needs on-board validation. Original code is available under [MIT](LICENSE). [Third-party notices](THIRD_PARTY.md) apply separately.

## Try it without a board

**Windows x64 preview** · [Download the simulator ZIP](https://github.com/ElegantJ/COMTOOL-STM32/releases/download/v0.1.0-alpha.1/COMTOOL-Simulator-Windows-x64.zip), extract it and launch `COMTOOL-Simulator.exe`. This preview is unsigned. Compare the output of the following command with `SHA256SUMS.txt` on the [release page](https://github.com/ElegantJ/COMTOOL-STM32/releases/tag/v0.1.0-alpha.1).

```powershell
Get-FileHash .\COMTOOL-Simulator-Windows-x64.zip -Algorithm SHA256
```

With Python 3.12 and MinGW-w64 GCC on Windows, run `python tools/simulator.py`. This builds the same LVGL interface as the firmware and opens a mouse-driven viewer. You can reopen `build-check/ui-host/COMTOOL-Simulator.exe` directly.

1. Select UART, then **配置** (Configure) → **应用配置** (Apply).
2. Wait for **就绪** (Ready). Choose **发送** (Send) → **发送一次** (Send once).
3. Open **监视** (Monitor). Click either row to inspect the bytes.

UART and SPI echo transmissions. I²C reads return increasing bytes starting at 0xA0. CAN loopback produces an RX event. The simulator does not open real ports, emulate external requests to slaves or verify timing and acknowledgement. Hardware messages in the UI refer to the virtual peer.

## Run the checks

Use Windows with Python 3.12 and MinGW-w64 GCC on PATH. From the directory containing this file, run:

```powershell
python tools/run_tests.py
python tools/generate_ui_font.py --check
python -m pip install Pillow
python tools/test_ui.py
python tools/simulator.py --test
```

Expect six passing suites, a glyph coverage report and PNGs in `build-check/ui-host/`. The last command uses simulated clicks to configure all four buses, send default data and inspect the monitor. No Keil installation or external slave board is needed. See [component notices](THIRD_PARTY.md) and [changes](CHANGELOG.md).

## Follow a request through the code

1. [The UI](Core/UI/COM_UI.c) submits a configuration and keeps a ticket for the selected bus.
2. [The service](Core/APP/com_service.c) queues a copy for the corresponding worker. [Its test](tests/test_service.c) changes the caller's buffer and drains buses in a different order.
3. [The LVGL test](tests/test_ui.c) switches from CAN to UART before completing the CAN request. It checks that the CAN page receives the result.

## Firmware boundaries

Open `MDK-ARM/COMTOOL.uvprojx` in Keil or run `python tools/build_check.py --toolchain "C:\Keil_v5\ARM\ARMCC\bin"` with your ARM Compiler 5 path. The script builds without flashing. Do not regenerate from the stale CubeMX project without reviewing the [merge notes](docs/ARCHITECTURE.md).

USART2 carries user data. USART1 emits diagnostic logs. Verify the [CH340C wiring concern](docs/DEBUG_LOG.md) on the actual board before powering it. Software tests cannot confirm real bus timing, transceiver behavior or signal integrity.
