# stm32-rover UART status

USART1: 115200, 8N1, no flow control. PA9 TX -> USB-TTL RXD,
common GND. PA10 is unused by the application.

USART3 connects to the HC-06 at 9600, 8N1, with no flow control. Connect
PB10 to HC-06 RXD, PB11 to HC-06 TXD, and share GND. Send uppercase ASCII
with LF or CRLF. On power-up the car is stopped in standby.

| Command | Behavior | Reply |
|---|---|---|
| `M` | Enter manual mode and stop | `OK MANUAL` |
| `F`, `B`, `L`, `R` | In manual mode, request forward, reverse, left, or right | `OK F`, `OK B`, `OK L`, `OK R` |
| `T` | Enter automatic tracking, with the existing 3 s wait on entry | `OK AUTO` |
| `S` | Stop and enter standby from any mode | `OK STANDBY` |
| `PING` | Keep the current state | `PONG` |

Invalid commands and oversized lines return `ERR COMMAND`. Empty lines are ignored.
USART3 receive errors return `ERR UART`. A direction command outside manual mode
returns `ERR STANDBY` or `ERR AUTO`, depending on the current mode.
Manual movement uses the existing 45% low-speed setting. For a turn, the inner
side is stopped. Send a valid direction command at intervals below 500 ms
for continuous manual movement. After 500 ms without one, the car stops and
stays in manual mode. `PING` and invalid commands leave the timer unchanged.
Automatic tracking uses only the existing sensor rules for movement and line
loss. The manual timeout applies exclusively to manual movement.

Startup output retains the serial identifier `firmware=MotorTest` and reports the configured mode, black_levels
(left to right), and speed_units=command_percent_not_measured.
Every 200 ms the main loop formats an ASCII status line terminated by CRLF:

* t_ms: HAL_GetTick milliseconds since reset (uint32 wrap applies).
* mode: FOLLOW in automatic mode, or OBSERVE in standby and manual mode.
* raw: latest real GPIO samples, PB8/PB6/PB7/PB15, left to right.
* black: the same samples compared with existing per-sensor black levels;
  1 means black. Current levels are 1111.
* action: existing STRAIGHT, LEFT, LEFT_HARD, RIGHT, RIGHT_HARD, LOST
  (0000), WIDE_CROSS (1111), UNCLEAR (other unsupported patterns), WAIT,
  OBSERVE.
* left_cmd/right_cmd: signed duty percentage commands, clamped to -100..100,
  before the existing motor direction reversal settings. These are NOT measured
  wheel speeds. No battery, current, encoder or distance values are invented.

Current speed presets: base 50, slow 45, fast 55. Stop commands remain zero.
The control period remains 10 ms and logging has a separate 200 ms scheduler.
The motor direction-change guard preserves the 20 ms delay while the main
loop continues servicing commands.

Transmission uses HAL_UART_Transmit_IT with a persistent 192-byte buffer;
formatting occurs only in the main loop. HAL return values are checked,
failures increment debugger variable line_uart_failures, and a transmission
still busy after 50 ms is aborted without waiting/retrying in a loop.
The IRQ only services the HAL UART handler. No printf redirection is used.

Clock check from actual sources: HSI nominal 8 MHz, no PLL, AHB/APB2 divide
by 1. USART1 takes PCLK2=8 MHz. The bundled HAL computes BRR=0x45 (69),
giving nominal 8000000/69=115942.03 baud (+0.644%). HSI tolerance adds to
this; the electrical clock/baud has not been measured on hardware.

To disable logging, set LINE_UART_LOG_ENABLED to 0 in Core/Inc/line_follow.h
and rebuild. USART1 initialization remains available; logging adds no motor
start command.

Build using the STM32 tool environment:

    cmake --preset Debug
    cmake --build --preset Debug

Build verified with bundled CMake 4.4.0 and Arm GCC 14.3.1:
stm32-rover.elf linked successfully with no compiler warnings. FLASH usage was
18992/65536 bytes and RAM usage was 2808/20480 bytes. Hardware download and
serial capture remain pending.

Manual ST-Link download:

1. Connect ST-Link SWDIO to PA13, SWCLK to PA14, GND to GND and target
   voltage reference to 3.3 V; power the board correctly.
2. Open STM32CubeProgrammer, select ST-LINK / SWD, and Connect.
3. Open build/Debug/stm32-rover.elf, choose Download with verification.
4. Open the USB-TTL COM port at 115200 8N1, no flow control, then reset/run.
   Lift the wheels before sending the first movement command from the phone.

Application code is in USER CODE regions and the independent `line_follow`
and `remote_control` modules. The USART1 and USART3 IRQ handlers are supplied
by the application. Leave IRQ generation disabled in CubeMX for these ports
to avoid duplicate handlers.
