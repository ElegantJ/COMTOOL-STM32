# 复现问题与贡献 · Contributing

中文和英文反馈都可以。Reports in Chinese or English are welcome.

## 报告问题 / Report a problem

先搜索已有记录。请给出提交号、环境、最短操作顺序、预期和实际结果，并标明 **PC 测试** 或 **实机**。反馈无需附上整个工程或私有日志。

Please include the commit, environment, shortest reproduction, expected behavior and actual result. Distinguish host tests from board measurements. Remove identifiers, private traffic and credentials from logs.

| 场景 / Context | Useful details / 建议附上 |
| --- | --- |
| PC | OS, Python and GCC versions, failing command, first error, relevant PNG |
| Board / 实机 | MCU, board revision, peer, connections, firmware version, timing or trace |
| UART | USART number, baud, parity, stop bits, exact bytes including LF |
| SPI / I²C | Roles, clock, SPI mode or 7-bit I²C address, transaction length |
| CAN | Mode, bitrate, standard/extended ID, data/remote, DLC, peer acknowledgement |

## 验证改动 / Check a change

1. 尽量用一个会失败的测试复现，再修复。Use a small failing case in [tests](tests) when possible.
2. 按 [README](README.md) 跑六组主机测试。Run the six host suites. For UI changes, also check glyphs and run the LVGL test.
3. 修改中断、时序或接线时，按[实机清单](docs/VALIDATION.md)记录板卡、步骤和结果。State which board checks were run and mark the rest untested.
4. 提交时说明问题、改动与验证范围。Keep generated Keil objects, user settings, personal data and unlicensed assets out of the change. Include source and license details for dependencies.

## 许可 / Licensing

原创代码按 [MIT](LICENSE) 许可贡献。请确认你有权提交改动，并在引入第三方材料时注明来源、版本和授权条款，更新[第三方声明](THIRD_PARTY.md)。

Submit original code under the [MIT license](LICENSE). Check that you have the right to contribute it. Preserve upstream notices and record third-party sources, versions and license terms in [THIRD_PARTY.md](THIRD_PARTY.md).
