![COMTOOL · STM32 touchscreen terminal for UART, SPI, I²C and classic CAN](docs/brand/banner.png)

<p align="center">
  <a href="README.md">简体中文</a>　·　
  <a href="https://github.com/ElegantJ/COMTOOL-STM32/releases/download/v0.1.0-alpha.1/COMTOOL-Simulator-Windows-x64.zip"><strong>Download for Windows</strong></a>　·　
  <a href="https://github.com/ElegantJ/COMTOOL-STM32/releases/tag/v0.1.0-alpha.1">Release notes</a>　·　
  <a href="docs/UI_MIGRATION.md">User guide (中文)</a>　·　
  <a href="CONTRIBUTING.md">Contribute</a>
</p>

**COMTOOL is a touchscreen bus terminal built on the STM32F407ZG.** Configure a bus, send hex or ASCII data, prepare replies and inspect traffic on a 480 × 320 display. The Windows simulator runs the same Chinese LVGL interface without a board.

The maintainer has verified communication on the physical device with the current firmware. [Validation scope](docs/VALIDATION.md) · [Host tests](https://github.com/ElegantJ/COMTOOL-STM32/actions/workflows/host.yml) · [MIT license](LICENSE)

## Try a UART round trip

[Download the Windows x64 ZIP](https://github.com/ElegantJ/COMTOOL-STM32/releases/download/v0.1.0-alpha.1/COMTOOL-Simulator-Windows-x64.zip), extract it and run `COMTOOL-Simulator.exe`. No Python or Keil installation is needed. Click to simulate a tap. The program never opens a physical serial port.

![Apply the UART settings, transmit seven bytes, compare TX with RX and open the received frame](docs/media/uart-demo.gif)

[Watch the HD video](https://github.com/ElegantJ/COMTOOL-STM32/raw/refs/heads/main/docs/media/uart-demo.mp4) · 19 seconds · Chinese UI with bilingual steps · Captured from the simulator using a virtual peer

1. Choose **UART → 配置** (Configure). Keep `115200 / 8N1` and click **应用配置** (Apply).
2. Wait for **就绪** (Ready). Open **发送** (Send) and click **发送一次** (Send once) with the default bytes `AA 55 01 00 02 0D 0A`.
3. Open **监视** (Monitor). The green TX row and blue RX row should each show seven bytes. Click the RX row to check the USART2 port and the received data.

<details>
<summary>Verify the download</summary>

This preview is unsigned. Compare the result below with [SHA256SUMS.txt for the same release](https://github.com/ElegantJ/COMTOOL-STM32/releases/download/v0.1.0-alpha.1/SHA256SUMS.txt).

```powershell
Get-FileHash .\COMTOOL-Simulator-Windows-x64.zip -Algorithm SHA256
```

</details>

## Bus capabilities

| Interface | Firmware | Windows simulator |
| --- | --- | --- |
| UART | USART2, 8 data bits, up to 64 B, optional LF-triggered reply | Echoes outgoing data |
| SPI | Controller or peripheral, modes 0–3, up to 32 B | Echoes controller transfers |
| I²C | 7-bit addressing at 100 kHz, 1–20 B reads and up to 62 B writes | Logs write payloads and returns incrementing bytes from `A0` on reads |
| Classic CAN | Standard and extended IDs, data and remote frames, six rates from 50 to 1000 kbit/s | Loopback produces RX, normal mode logs TX only, silent mode blocks sending |

You can load replies in the simulator. It does not simulate an external controller requesting them. Arbitration, real acknowledgements, DMA timing and electrical behavior require hardware. See the [UI guide](docs/UI_MIGRATION.md) for configuration and response limits.

## Build for the board

Open [COMTOOL.uvprojx](MDK-ARM/COMTOOL.uvprojx) in Keil or supply your **ARM Compiler 5** directory from the repository root.

```powershell
python tools/build_check.py --toolchain "C:\Keil_v5\ARM\ARMCC\bin"
```

You can also set `ARMCC_BIN`. The script writes HEX, AXF, a map and a build log to `build-check/` without flashing.

> **Check your board revision before wiring.** USART2 (PA2/PA3) carries user traffic. USART1 (115200 8N1) emits diagnostics. Check the [CH340C TX/RX connections](docs/DEBUG_LOG.md). The prototype uses PA11/PA12, a TJA1050 and a 120 Ω termination resistor for CAN. Review [termination](docs/VALIDATION.md) before adding another node.

## Run from source and test

On Windows, put Python 3.12 and MinGW-w64 GCC on PATH. Run `python tools/simulator.py` from the repository root. The first launch builds LVGL.

| Check | Command |
| --- | --- |
| Keil paths and documentation links | `python tools/check_project.py` |
| Logging, service and four drivers | `python tools/run_tests.py` |
| Chinese glyph coverage | `python tools/generate_ui_font.py --check` |
| LVGL rendering and navigation | Run `python -m pip install Pillow`, then `python tools/test_ui.py` |
| Configuration, sending and monitor on four virtual buses | `python tools/simulator.py --test` |

UI tests write PNGs to `build-check/ui-host/`. Neither host tests nor firmware builds need a separate peer board.

## Trace an asynchronous request

What happens if you switch to UART before a CAN configuration completes? [The UI](Core/UI/COM_UI.c) keeps a ticket for each bus. [The service](Core/APP/com_service.c) copies each request into a queue for the corresponding FreeRTOS task. When the result arrives, the UI matches both the ticket and the bus. Explore the [screen-switch test](tests/test_ui.c) and [queue-order test](tests/test_service.c).

- [Architecture and memory](docs/ARCHITECTURE.md) · Consult the merge checklist before regenerating a CubeMX project.
- [Hardware validation](docs/VALIDATION.md) · [Known limitations](docs/REVIEW.md) · [Changelog](CHANGELOG.md)
- [Report an issue](https://github.com/ElegantJ/COMTOOL-STM32/issues/new?template=reproduction.md) with the version, board or simulator, settings and a short reproduction with private data removed.

## License and artwork

Original code is [MIT licensed](LICENSE). Libraries, fonts and vendor code retain their [own notices](THIRD_PARTY.md). [Logo and banner sources](docs/brand/README.md) are available in SVG. The banner shows a board illustration with the actual LVGL screen.
