# COMTOOL · 项目标识与演示

<img src="logo.png" width="112" height="112" alt="COMTOOL 标志">

图标由开口的 C、数字方波和信号接点组成。底色为深蓝 `#0A1825`，走线为薄荷绿 `#62ECC1`，接点为蓝色 `#55BAFF`。仓库横幅使用[终端的 UART 渲染图](../images/ui-send.png)，板卡轮廓仅供示意，不能当作实际 PCB 布局或接线图。

| 用途 / Asset | 文件 / Files |
| --- | --- |
| 项目标识 / Logo | [SVG](logo.svg) · [512 × 512 PNG](logo.png) |
| 仓库横幅 / README banner | [SVG](banner.svg) · [2400 × 840 PNG](banner.png) |
| 分享预览图 / Social preview | [1280 × 640 PNG](social-preview.png) |
| 模拟器演示 / UART walkthrough | [GIF](../media/uart-demo.gif) · [MP4](../media/uart-demo.mp4) |

演示使用模拟器的 LVGL 显示缓冲区。脚本通过指针事件依次配置 UART、发送默认的七个字节、打开监视页和接收详情，并核对回显。鼠标轨迹、点击提示和双语说明为演示标注。视频无声，长 19.2 秒，1600 × 800，25 帧/秒。

The wordmark is drawn as paths. The banner embeds the real UART screen inside an illustrative board. The walkthrough captures the simulator framebuffer with scripted pointer events, a cursor overlay and bilingual captions. It shows virtual UART traffic.
