# 架构与维护约定

## 模块划分

```mermaid
flowchart TB
    UI[LVGL 页面 / GUI 单任务] -->|复制配置或发送请求| S[com_service]
    S --> Q1[UART 队列 / UART 任务]
    S --> Q2[SPI 队列 / SPI 任务]
    S --> Q3[I2C 队列 / I2C 任务]
    S --> Q4[CAN 队列 / CAN 任务]
    Q1 --> D1[BSP_USART]
    Q2 --> D2[BSP_SPI]
    Q3 --> D3[BSP_I2C]
    Q4 --> D4[BSP_CAN]
    D1 & D2 & D3 & D4 --> HAL[STM32 HAL / 外设]
    HAL --> ISR[HAL 中断回调]
    ISR -->|复制事件，ISR 专用接口| E[com_events]
    Q1 & Q2 & Q3 & Q4 -->|配置结果 / 发送错误| E
    E -->|最多每轮处理 12 项| UI
```

| 位置 | 职责 | 禁止的依赖 |
|---|---|---|
| `Core/Inc/com_types.h` | 总线编号、配置、事件数据契约 | 不引入 LVGL、FreeRTOS 头文件 |
| `Core/Inc/com_events.h` | 任务/中断事件接口契约 | 不公开队列句柄 |
| `Core/APP/com_service.*` | 每总线队列、任务、配置与发送顺序 | 不读取页面状态 |
| `Core/APP/com_events.c` | 事件复制、队列与丢弃统计 | 不调用 LVGL |
| `Core/APP/com_parse.c` | 有边界检查的纯输入解析 | 不依赖硬件或 RTOS |
| `Core/BSP/{usart,BSP_SPI,BSP_I2C,BSP_CAN}` | 外设状态、收发和 HAL 回调 | 不包含 app.h/UI 头文件、不访问 UI 对象 |
| `Core/UI` | 参数表单、日志格式化、有限长度历史 | 不访问 HAL 外设句柄、不直接操作队列 |
| `Core/APP/app.c` | 启动、GUI 事件消费、故障钩子 | 不负责具体总线事务 |
| `Core/Src` | 原有 Cube 外设和中断入口 | 不放页面逻辑 |

配置值仍使用 HAL 的参数编码，UI 通过 `main.h` 获取这些常量；这是当前 STM32 固件边界，并非可直接跨 MCU 使用的完全抽象 HAL。下一步移植其他 MCU 时，可改为独立枚举，并在 BSP 做转换。

## 所有权与时序

1. `com_configure(bus, config)` 与 `com_send(bus, data, len)` 将请求复制到对应总线队列，立即返回“入队成功/失败”。入队成功不等于发送成功。
2. 一条总线只有一个任务可以发起配置和发送，同一队列严格按 FIFO 执行。其他总线独立推进，不再共享发送队列，也没有单独重配置任务抢占同一外设。
3. 请求的目标由入队时的 `ComBus` 决定。切换页面不会改变待发送请求或丢弃待配置请求。
4. 收发缓冲区、从机状态、CAN 句柄均在 BSP 文件内私有；HAL 生成的 huart/hi2c/hspi 保留生成器结构。原来的 `J_i2c`、公开队列、`slave_transmit_flag`、`is_reconf_success` 等已移除。
5. UI 对象只由 GUI 任务访问；驱动通过不含 LVGL 类型的事件接口报告日志。UI 使用请求票据查询保留的完成结果，每条总线最多一个未确认的 UI 请求，避免显示队列丢失配置回报后误判状态。
6. GUI 分别保存配置草稿和成功配置；“撤销修改”恢复成功副本。失败配置不承诺恢复旧硬件状态，需依据错误反馈重新应用。
7. SPI/I2C 从机由外部主机驱动，热配置遇到当前事务会返回 BUSY；不在事务中途强制切换模式。
8. 启动时先建立所有队列再启动调度，UART 接收在任务中启用。SPI、CAN 需先应用配置；I2C 默认主机，原命令格式保持不变。

## 调度、队列与内存

| 项目 | 当前设置 |
|---|---|
| GUI | 优先级 3，4096 words = 16 KiB 栈，约 5 ms 调度间隔 |
| UART / SPI / I2C / CAN 任务 | 各优先级 2，768 words = 3 KiB 栈 |
| 每总线命令队列 | 8 项，配置与发送共用同一 FIFO |
| 事件队列 | 32 项，按值复制，满时丢弃并累计计数 |
| GUI 日志 | 当前协议共享 40 条历史，切换协议清空；每轮最多取 12 个事件 |
| UART DMA | USART2 业务串口 128 字节循环缓冲；HT/TC/IDLE 分段输出，单事件最多 64 字节 |
| SPI | 单次最多 32 字节，保留软件 CS / EXTI 从机方式 |
| I2C | 主机读/从机显示最多 20 字节；额外保护空间用于 HAL STOP 收尾 |
| CAN | Classic CAN，一帧 0–8 字节，不是 CAN FD |

GUI 优先级高于仍使用阻塞 HAL 的通信任务，避免单条总线等待超时阻塞界面。同优先级通信任务由 FreeRTOS 时间片调度。UART/SPI/I2C 主机暂未全部改成 DMA 异步事务；没有宣称所有收发均为 DMA。

RTOS 接口相关 IRQ 使用抢占优先级 5：USART1/2、相关 DMA、I2C1 EV/ER、SPI1、EXTI4、CAN1 RX0/SCE。TIM6 仍为 0，不调用 FreeRTOS 队列。断言、分配失败、栈溢出会进入 `Error_Handler()`，不再通过通信串口打印后继续运行。

ARM Compiler 5 全量构建显示 RW+ZI 为 130,752 B，约 127.69 KiB，128 KiB SRAM 静态余量 320 字节。这包含预留的 FreeRTOS 50 KiB 堆、LVGL 48 KiB 堆、16 KiB 主栈及 8 KiB C 库堆。新增静态数组很容易超出链接容量。实机还要测 `xPortGetFreeHeapSize()`、`xPortGetMinimumEverFreeHeapSize()` 和任务栈水位。中文子集字体存于 Flash，详见 [UI_MIGRATION.md](UI_MIGRATION.md)。

日志是有界显示通道，不是无损采集存储。GUI 会统计各协议数据，但只保存当前协议历史；队列拥塞时也可能丢失日志/错误提示，累计丢弃数会提醒用户。操作完成状态通过独立的保留结果查询。若需要无损记录，应增加独立采集缓存、存储或 PC 上传通道，不能只增大显示队列。

## 调试日志

USART1/CH340C 专用于固定 115200 8N1 日志；UART 业务配置/收发移至 USART2 排针。512 B 静态缓冲以 TXE IRQ 排空，不增加任务或堆分配。普通日志不在 ISR 格式化，致命错误使用有上限的直接寄存器输出。串口分工、日志等级和原理图接线疑点见 [DEBUG_LOG.md](DEBUG_LOG.md)。

## CAN 板级实现

`BSP_CAN/bsp_can.c` 独立维护 CAN1。原理图为 PA11=RX、PA12=TX、AF9，TJA1050 的 S 接地，无 MCU 待机控制引脚。R8 为板载 120Ω。

PCLK1=42 MHz；总位时间为 1+16+4=21 TQ，SJW=1 TQ，采样点约 80.95%。50k/100k/125k/250k/500k/1M 的分频依次为 40/20/16/8/4/2。驱动实时读取 PCLK1 并校验整除，不把 APB 定时器倍频当成 CAN 时钟。

滤波器 bank 0、32 位掩码、FIFO0 接收所有 ID；UI 的 ID 是发送 ID。支持标准/扩展、数据/远程、正常/回环/静默/静默回环。UI 单独选择远程帧 DLC，并生成相应长度的占位数据交给原 BSP；远程帧不发送 payload。

发送成功以 TXOK 为准；100 ms 内未完成则撤销请求。撤销仍无法完成则停止 CAN，要求重新配置。自动 bus-off 恢复开启，错误状态和 FIFO 溢出经事件报告。RX IRQ 单次最多取 3 帧，避免持续流量让中断无限循环。

## CubeMX 再生成清单

原工程的 `.ioc` 快照已过期，未收录。如需使用 CubeMX，建议先在单独导出目录生成，再比较合并：

- USART2 PA2/PA3，DMA1 Stream5 Channel4；启用 DMA1 时钟及 Stream5 IRQ。
- USART2 RX 为 DMA_CIRCULAR；USART1 固定 115200/8N1、TX-only，IRQ 转交 debug_log_irq，不使用 DMA2 Stream2。
- I2C1 EV 与 ER 都启用，优先级 5。
- SPI1 RX/TX DMA、SPI1 IRQ 优先级 5；PA4 的主机输出/从机 EXTI 由 BSP 动态设置。
- CAN1 PA11/PA12 的初始化和 MSP/IRQ 由当前 BSP 提供；若改为 Cube 生成 `can.c`，应迁移板级职责并删除重复 MSP/IRQ，不能直接同时编译两套。
- HAL_CAN_MODULE_ENABLED、HAL CAN 源文件、Core/APP 新增源文件必须保留。
- 保留 FreeRTOS 的 SysTick/PendSV/SVC 接线以及栈溢出、分配失败、断言钩子。
