# STM32 寻迹小车

基于 STM32F103C8T6 的四轮小车，支持手机蓝牙遥控和四路红外自动寻迹。项目使用 Visual Studio Code（VS Code）开发和调试，使用 STM32CubeMX 配置芯片外设。

## 已实现功能

- **蓝牙手动遥控**。手机通过 HC-06 发送前进、后退、左转和右转指令。进入手动模式后，连续 500 ms 未收到有效方向指令会停车，手动模式继续保持。持续行驶时，重复发送方向指令的间隔需小于 500 ms。
- **自动寻迹**。四路 TCRT5000 数字信号用于识别黑线位置，固件调节左右电机速度。进入自动模式约 3 秒后开始寻迹，丢线停车。500 ms 超时只用于手动模式。
- **待机与停车**。上电后进入待机。收到 `S` 时停车并回到待机。
- **电机控制与串口调试**。TB6612FNG 分别驱动左右两侧电机。TIM2 输出 PWM，固件带换向保护。USART1 以 115200 8N1 输出红外读数、动作和电机速度指令。

## 开发软件与安装

| 软件 | 用途 |
| --- | --- |
| **Visual Studio Code（VS Code）** | 编辑源码、配置构建和进行 ST-Link 调试 |
| **STM32CubeMX** | 打开 `stm32-rover.ioc`，查看或修改 STM32 引脚、时钟和外设配置，需要时生成初始化代码 |
| **STM32CubeProgrammer** | 通过 ST-Link 将编译生成的 ELF 手动烧录到开发板 |
| **Arm GNU Toolchain、CMake、Ninja** | 编译、链接和生成固件 |

### 安装 VS Code 扩展

1. 安装 VS Code 和 STM32CubeMX。在 VS Code 按 `Ctrl+Shift+X` 打开「扩展」。
2. 搜索并安装 STMicroelectronics 发布的 **STM32CubeIDE for Visual Studio Code**。也可以搜索扩展 ID `@id:stmicroelectronics.stm32-vscode-extension`。这个扩展包包含 STM32 工具管理、CMake 构建、代码补全和 ST-Link 调试组件。
3. 确认 **CMake Tools**（`ms-vscode.cmake-tools`）已安装。它随 STM32 扩展包安装，若未自动装上，可在扩展面板单独安装。
4. 用「文件 → 打开文件夹」打开 `stm32-rover` 根目录。如果扩展提示安装 STM32 工具包，按提示安装项目所需的 Arm GNU 工具链、CMake、Ninja 和 ST-Link 调试工具。
5. 选择 **Debug** 配置预设和构建预设，完成配置与构建。使用 ST-Link 调试时，在「运行和调试」中选择 `stm32-rover: Launch ST-Link GDB Server`。

## 接线与使用

先按 [硬件接线说明](hardware/docs/wiring.md) 核对供电、公共地、STM32 与各模块的连接。

在可调用 Arm GCC、CMake 和 Ninja 的 STM32 工具环境中，从项目根目录构建。

```sh
cmake --preset Debug
cmake --build --preset Debug
```

使用 ST-Link 和 STM32CubeProgrammer 手动烧录 `build/Debug/stm32-rover.elf`。首次检查动作时架空车轮。

手机连接 HC-06 的经典蓝牙串口。HC-06 和 STM32 之间使用 USART3，9600 8N1，无流控。手机每行发送一条大写 ASCII 指令，行尾使用 LF 或 CR+LF。

| 指令 | 动作 | 成功回复 |
| --- | --- | --- |
| `M` | 进入手动模式并保持停车 | `OK MANUAL` |
| `F` / `B` | 手动前进 / 后退 | `OK F` / `OK B` |
| `L` / `R` | 手动左转 / 右转，转弯内侧停车 | `OK L` / `OK R` |
| `T` | 进入自动寻迹 | `OK AUTO` |
| `S` | 停车并回到待机 | `OK STANDBY` |
| `PING` | 检查蓝牙通信，保持当前状态 | `PONG` |

方向指令仅在手动模式有效。固件可返回 `ERR STANDBY`、`ERR AUTO`、`ERR COMMAND` 或 `ERR UART` 以区分错误原因。更多日志说明见 [串口调试说明](hardware/docs/UART_STATUS.md)。

## 智能避障路线图

**规划中。** 目标是让小车接收起点和终点信息后，全程自主前往目标，持续检测障碍，必要时减速、停车、绕行并重新规划路线。

1. **障碍检测与停车**。验证测距模块的覆盖范围和测距可靠性。无法确认前方可通行时，先停车。
2. **从起点到终点的自主导航**。定义目标输入和定位方案，建立可通行路线。遇到障碍时规划绕行，绕行后继续前往目标，抵达后停车。
3. **与现有模式联动**。手动模式下，规划拦截朝已检测障碍物移动的指令。寻迹模式下，规划绕过障碍后重新找线，再恢复寻迹。各模式收到 `S` 时优先停车。
