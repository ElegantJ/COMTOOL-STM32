# 版本记录 · Changelog

## 未发布 · Unreleased

- 维护者已确认当前固件在实机上通信正常，详见[验证范围](docs/VALIDATION.md)。
- 新增项目标识、首页横幅和带双语标注的 [UART 模拟器演示](docs/media/uart-demo.gif)。中英文首页列出实际固件与模拟器的功能范围。

## [0.1.0-alpha.1](https://github.com/ElegantJ/COMTOOL-STM32/releases/tag/v0.1.0-alpha.1) · 2026-12-25 · 首次公开预览

从毕业设计的工作区整理首个独立版本。保留固件源码、ARM Compiler 5 工程和主机测试，排除历史构建输出、个人 IDE 状态、原理图、过期 CubeMX 工程及第三方按键与旧绘图字库。

- STM32F407ZG 触屏端支持 UART、SPI、I²C 和经典 CAN。各总线独立处理请求，配置确认通过请求编号返回。
- Windows 模拟器使用与固件相同的 LVGL 页面。鼠标操作、虚拟回显和无窗口回归测试均无需开发板。
- 发布包附带 SHA-256 校验值、双语入门说明、[MIT 许可证](LICENSE)及相关第三方声明。
- 增加主机自动测试，覆盖服务、驱动、字形、交互和四条虚拟总线。固件需要在本地用 ARM Compiler 5 另行构建。
- 本版首次发布时尚未完成实机测试。上板前检查 [CH340C 接线](docs/DEBUG_LOG.md)。不要据主机测试推断真实吞吐量或丢包率。

**English** · First firmware and Windows simulator preview. The desktop viewer runs the firmware UI with virtual peripherals. Host tests and a local ARM build passed. The maintainer subsequently confirmed communication on hardware.
