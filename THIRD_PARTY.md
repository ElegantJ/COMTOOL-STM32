# Third-party notices · 第三方组件

COMTOOL 原创代码采用 [MIT 许可证](LICENSE)。下表中的第三方组件、字体及厂商生成代码保留各自的许可和版权声明。

The project [MIT license](LICENSE) covers original contributions only. Keep the upstream notices when redistributing these components or binaries that include them. Component-specific file headers take precedence over this inventory.

| Component | Included material and notices |
| --- | --- |
| STM32F4 HAL | Selected sources and headers. [ST notice](Drivers/STM32F4xx_HAL_Driver/LICENSE.txt) and [BSD terms](Drivers/STM32F4xx_HAL_Driver/BSD-3-Clause.txt). |
| CMSIS | [Core headers](Drivers/CMSIS/LICENSE.txt) and [STM32F4 device headers](Drivers/CMSIS/Device/ST/STM32F4xx/LICENSE.txt). |
| STM32 startup and generated code | Original STMicroelectronics notices in `Core/Src`, `Core/Inc` and [startup assembly](MDK-ARM/startup_stm32f407xx.s). Includes local board changes. |
| FreeRTOS Kernel 10.4.6 | [MIT notice in the kernel](Middlewares/FreeRTOS/include/FreeRTOS.h). Includes the RVDS Cortex-M4F port, heap_4 and project configuration. |
| LVGL 8.3.11 | [MIT](Middlewares/LVGL/LICENCE.txt). Selected source, local configuration and port files. Embedded libraries in [src/extra/libs](Middlewares/LVGL/src/extra/libs) retain their respective notices. |
| LVGL fonts | [Montserrat](Middlewares/LVGL/Montserrat-OFL.txt) and [Font Awesome 5](Middlewares/LVGL/Font-Awesome-LICENSE.txt) glyphs in the enabled bitmap fonts. |
| Chinese UI subset | [Source and modifications](Core/UI/fonts/NOTICE.txt), [SIL OFL 1.1](Core/UI/fonts/OFL.txt) and [manifest](Core/UI/fonts/manifest.json). Generated Noto Sans SC subset for fixed UI labels. |

The Keil compiler, user-specific IDE settings, full desktop fonts and original board design files are not distributed here.
