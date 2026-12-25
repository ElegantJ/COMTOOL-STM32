# USB / CH340C 调试日志

## 接口与打开方式

USB 供电 + CH340C 端使用 **USART1，固定 115200 baud、8 数据位、无校验、1 停止位、无流控**。PC 串口助手选择 CH340 对应的 COM 口，用文本接收。先打开串口再复位开发板可看到启动日志；程序运行后每 10 秒有一条 HEALTH 状态日志。本次只增加日志输出，没有增加 USB 命令控制台。

UART 业务收发已迁到板上 **U2 外接串口排针：PA2 / USART2_TX、PA3 / USART2_RX**。屏幕上的波特率、校验、主动发送和 LF 应答配置均控制 USART2，不影响 USB 日志口。USART2 使用 DMA1 Stream5 Channel4 循环接收，屏幕日志标记 U2。USART1 的接收 DMA 已移除，不再作为第二路业务接收源。

### 原理图接线需要核对

原型板原理图（未收录） 将 MCU PA9 标为 USART1_TX、PA10 标为 USART1_RX；U81 CH340C 的 pin 2 TXD 也接 USART1_TX，pin 3 RXD 接 USART1_RX。这张图呈现的是 TX 对 TX、RX 对 RX。


正常的 UART 连接应为 **STM32 PA9/TX → CH340C pin 3/RXD**，**CH340C pin 2/TXD → STM32 PA10/RX**。如果 PCB 与该图一致，需要修正这两条网络；TX 对 TX 会形成输出冲突，单靠波特率或固件配置不能解决。本次固件使用标准 USART1_TX 输出，没有用软件串口掩盖硬件问题。未接触实物，不能认定 PCB 一定与图一致；烧录前应按实际 PCB 核对连接。引脚定义可查 [WCH CH340 官方资料入口](https://www.wch.cn/products/CH340.html)。

## 默认输出

日志为 ASCII 文本，格式为 `[开机毫秒][级别][模块] 内容`，以 CRLF 结束。例如下列为格式示例，数值不是实机测量：

```text
[0000000123][I][BOOT] COMTOOL ...; SYS=168000000 Hz
[0000000124][I][RESET] RCC_CSR=0x...
[0000001200][I][GUI] ready 480x320, CJK font enabled
[0000008200][I][RESULT] bus=0 ticket=1 op=1 OK stackFree=...B
[0000010000][I][HEALTH] heap=... min=... GUIstack=...B LVfree=... max=... evtDrop=0 logDrop=0
```

- BOOT / RESET：固件构建时间、CPU 时钟、串口分工、RCC 复位原因寄存器；打印后清除复位标志。
- LCD / TOUCH / APP / GUI：显示与触摸初始化阶段、任务创建和调度启动、GUI 就绪。
- REQUEST（DEBUG）：请求总线、票据、操作和长度。
- RESULT：配置/应答装载完成、失败状态，以及成功配置/装载时当前通信任务的历史最小剩余栈字节数。入队失败输出 QUEUE 警告。
- UART2 / SPI / I2C / CAN：成功应用的配置。UART/SPI 的部分字段保留 HAL 十六进制编码；I2C 地址显示七位地址。
- BUS：驱动错误；DEBUG 级别还输出收发方向、端口、CAN ID/RTR、长度和最多前 16 个数据字节。
- LVGL：启用 LVGL 的 WARN/ERROR 日志回调，包含其函数/行号信息；长消息会截断。
- HEALTH：每 10 秒打印 FreeRTOS 当前/历史最小剩余堆、GUI 历史最小剩余栈、LVGL 当前可用/最大连续空闲块、事件队列丢弃数和调试日志入队丢弃数。

`bus`：0=UART2，1=SPI，2=I2C，3=CAN。`op`：0=发送，1=配置，2=装载/清零应答。HAL 状态：0=OK、1=ERROR、2=BUSY、3=TIMEOUT。HEALTH 中内存和栈的单位均为字节。

## 等级和代码接口

默认 `DEBUG_LOG_LEVEL=3`：输出错误、警告和信息，不逐帧打印通信数据。可在 `Core/Inc/debug_log.h` 修改默认值，或在 Keil/EIDE 的预处理宏中统一定义。命令行构建可覆盖：

```powershell
python tools/build_check.py --log-level 4
```

0=关闭普通日志、1=错误、2=警告、3=信息、4=调试与收发摘要。故障诊断输出不受普通日志等级限制。完整构建后 HEX 都输出至 `build-check/COMTOOL.hex`，不自动烧录。

业务代码使用：

```c
#include "debug_log.h"
LOG_I("MODULE", "started, count=%u", count);
LOG_W("MODULE", "retry status=%u", status);
LOG_E("MODULE", "failed code=0x%08lX", (unsigned long)error);
LOG_D("MODULE", "details=%u", value);
```

`LOG_*` 用于任务或启动上下文。不要在中断中格式化日志；普通日志函数会忽略中断内调用。驱动中断沿用 `com_events` 上报，GUI 任务再输出日志。Keil MicroLIB 的 `printf/fputc` 也重定向到 USART1，但按字符入队，多个任务可能交错；优先用一次调用提交完整行的 `LOG_*`。

## 实现与边界

`Core/APP/debug_log.c` 使用 512 B 静态环形缓冲（可用 511 B），USART1 TXE 中断逐字节发送。格式化在调用任务栈上完成，单条最多 175 B，超长以 `...` 标记。短临界区只负责整条入队和启动中断；满时整条丢弃并递增计数，不等待 PC、USB 枚举或 UART 发送完成。无新增任务、RTOS 队列或动态内存分配。

`debug_log_panic()` 用于即将停机的路径：关中断、放弃尚未发出的普通日志，使用有循环次数上限的 USART 寄存器轮询打印原因及 CFSR/HFSR/MMFAR/BFAR。已接入 Error_Handler、FreeRTOS 断言/分配失败/栈溢出、LVGL 断言、NMI/HardFault/MemManage/BusFault/UsageFault。不依赖 HAL tick、任务调度、堆分配或 printf；时钟/USART 尚未初始化、严重栈损坏或供电故障时仍可能无法输出。MMFAR/BFAR 应结合 CFSR 的有效位解释。

日志是有损诊断通道。DEBUG 下高速流量可能超过 115200 波特率或缓冲容量；事件队列中的日志也可能先丢失。`logDrop=0` 只表示本机入队未满，不证明 PC 已收到全部内容。实际通信是否成功以业务接口和对端测量为准。

## 验证

- 六组原生测试：日志环绕/整条丢弃/截断/临界区恢复/ISR 禁用/故障轮询上限，以及原五组通信测试。
- UART 测试明确断言配置、发送、DMA 启动和错误恢复只使用 USART2；USART1 回调不会产生业务接收或应答。
- 真实 LVGL 交互/布局/反复开关页面测试及 180 个中文字形检查通过。
- ARM Compiler 5 完整编译链接；Keil、EIDE 已登记日志源文件。另编译检查日志等级 0 和 4 的条件分支。

首个 GitHub 预览版默认 INFO 构建占用 ROM 278,196 B（全新克隆，数值随构建路径变化），RW+ZI 130,752 B（127.69 KiB），128 KiB 普通 SRAM 静态余量 320 B。这个数字已包含预留的 LVGL/RTOS 堆，运行时可用堆和栈需要查看 HEALTH。完整数字见 `build-check/COMTOOL.map`。

维护者已确认当前固件实机通信正常，详见[验证记录](VALIDATION.md)。复测调试口时，请单独记录 CH340 接线与枚举、115200 文本输出、复位启动日志、修改 UART2 参数后的日志口参数、不同负载下的 HEALTH 和丢弃数。
