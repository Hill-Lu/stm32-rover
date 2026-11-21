# 四路红外寻迹使用说明

> 以下记录的是早期单独寻迹固件。当前固件上电待机，手机发送 `T` 进入寻迹。串口和运行说明见 [UART_STATUS.md](UART_STATUS.md)。

## 当前状态

- 当前 `LINE_RUN_MODE = LINE_MODE_TRACK`：上电先让左右两组（四个轮子）以 35% 占空比前进 2 秒，然后停车 3 秒，再根据传感器状态寻迹。每次复位都会重复此流程。需要观察时改为 `LINE_MODE_OBSERVE`；启动前进仍会执行，随后停车观察。
- 已移除原来的定时前进、后退、转弯演示。
- 每 10ms 读取一次，不加滤波；先观察实际信号是否稳定。
- `.ioc` 和生成代码一致：从车辆左到右为 PB8、PB6、PB7、PB15，均为输入、无上下拉。
- A 通道右侧：PA4/PA5、PA2/TIM2_CH3；B 通道左侧：PA6/PA7、PA3/TIM2_CH4。
- TIM2 时钟 8MHz，PSC=7、ARR=999，PWM1、High，频率为 1kHz。
- 保留 `main.c` 中 `LEFT_REVERSED=0`、`RIGHT_REVERSED=0` 以及电机方向实现。
- STBY 固定接 3.3V 属于外部接线，软件无法核验。

## 文件和参数

- `Core/Inc/line_follow.h`：运行模式、四路黑线电平、速度、调度周期、串口开关。
- `Core/Src/line_follow.c`：读取、black 转换、规则控制、可选日志。
- `Core/Src/main.c`：仅在 USER CODE 区加入头文件及初始化/循环调用，删除演示。
- 顶层 `CMakeLists.txt`：接入新源文件。未改 CubeMX 自动重写的子目录构建文件。

四个 `IR_*_BLACK_LEVEL` 默认都是 1，**只是尚未实测的默认值**。分别测出每路在黑线上时 DO 为 0 还是 1，再修改对应配置。`black[i]=1` 始终表示该探头检测到黑线。

速度是 PWM 占空比百分数：`LINE_BASE_SPEED=30`、`LINE_SLOW_SPEED=20`、`LINE_FAST_SPEED=40`。循迹行驶占空比范围为 20%～40%；急转弯时内侧仍为 0%，停车仍为 0%。实际起转和循迹效果需根据电池、负载和电机实测。

## 当前没有串口：先在 CubeMX 补配

当前 `.ioc` 没有 USART，源代码也没有 `huart1`，因此 `LINE_UART_LOG_ENABLED` 默认 0；不影响传感器读取和控制。也可以先用调试器观察 `line_raw[4]`、`black[4]`、`line_action`、`line_left`、`line_right`。

要用串口观察：

1. 打开 `stm32-rover.ioc`，Connectivity → USART1 → Asynchronous。
2. 使用默认 PA9=USART1_TX、PA10=USART1_RX，不重映射到 PB6/PB7（它们已用于红外）。
3. 配置 Baud Rate=115200、Word Length=8 Bits、Parity=None、Stop Bits=1、Hardware Flow Control=None，收发模式。无需 DMA 或 USART 中断。
4. 保持 CMake 工程、Keep User Code，然后生成代码。确认生成 `huart1`，并且 `MX_USART1_UART_Init()` 在 `LineFollow_Init()` 之前执行；HAL UART 模块和源文件应由 CubeMX 加入构建。
5. 将 `line_follow.h` 的 `LINE_UART_LOG_ENABLED` 改为 1，重新编译下载。
6. 使用 3.3V TTL USB 串口模块：PA9 接模块 RX、GND 共地；需要接收时 PA10 接模块 TX。不要连接 RS232 电平，也不要让模块向 STM32 输入 5V。
7. 电脑串口助手设置 115200、8N1，每 200ms 一行，例如：

   `raw=0110, black=0110, action=OBSERVE, left=0, right=0`

`raw` 是物理 DO，`black` 是按独立有效电平转换后的结果；两者未必相同。顺序始终是车辆左到右。日志为 ASCII，缓冲区 88 字节，每次发送超时上限 8ms、不重试；正常发送小于 8ms，不使用 printf 重定向。若接入其他任务，应重新评估串口时间预算。

## 首次下载与校准

1. **电机电池断开**，用安全的逻辑电源供电；保留观察模式，编译下载。
2. 红外只接 DO，不接 AO。确认 DO 输出电压适配 MCU 输入。
3. 把每个探头依次放到白底、黑线上，记录 raw，修改各路 `IR_*_BLACK_LEVEL`，重新编译下载。
4. 确认白底为 black=0、黑线为 black=1；调整安装高度和间距，让车居中时为 `0110`，外侧两路落在白底。
5. 用手移动车或黑线，确认左右排列正确、输出稳定。启动前进 2 秒结束后，观察模式显示 OBSERVE、速度为 0。

## 切换到低速寻迹

1. 数据确认正确后，断开电机电池，将 `LINE_RUN_MODE` 改为 `LINE_MODE_TRACK`，重新编译下载。
2. **先架起轮子，再接电机电池**。程序启动后先以 35% 占空比前进 2 秒，此期间不采集红外；随后停车 3 秒并持续采集，日志动作是 WAIT。
3. 让探头产生 `0110`，停车等待结束后检查左右轮是否均向前；产生左偏/右偏输入检查慢侧是否正确。每次复位都会重新执行前进和等待。
4. 验证通过后再放到地面进行低速测试；需要停止时断开电机电源。电池接入前后保持共地。
5. 若无法起转，小幅调整集中速度参数并重新验证。第一版不做 PID、不反转、不搜索。

| black | 动作 | 左侧 / 右侧占空比 |
|---|---|---|
| 0110 | STRAIGHT | 30 / 30 |
| 0100、1100 | LEFT | 20 / 40 |
| 1000 | LEFT_HARD | 0 / 40 |
| 0010、0011 | RIGHT | 40 / 20 |
| 0001 | RIGHT_HARD | 40 / 0 |
| 0000 | LOST | 0 / 0 |
| 1111 | WIDE_CROSS | 0 / 0 |
| 其他 | UNCLEAR | 0 / 0 |

停车状态在下一次有效输入时可恢复；没有锁定停车或盲目搜索。观察模式和启动等待期间动作名分别为 OBSERVE、WAIT，black 仍照常更新。

## 编译

使用工程原有 STM32Cube CMake/Ninja/GCC 工具链，执行 `cmake --build --preset Debug`。若终端 PATH 中没有 cmake，可使用 IDE 的构建按钮或 STM32Cube 安装目录内 cmake 的完整路径。

当前寻迹模式配置已编译链接通过，输出为 `build/Debug/stm32-rover.elf`。尚未配置的 USART1 日志分支需要补配后重新编译；没有自动烧录，没有进行实机验证。
