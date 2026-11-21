#include "main.h"
#include "line_follow.h"

#if (IR_LEFT_OUTER_BLACK_LEVEL != 0 && IR_LEFT_OUTER_BLACK_LEVEL != 1) || \
    (IR_LEFT_INNER_BLACK_LEVEL != 0 && IR_LEFT_INNER_BLACK_LEVEL != 1) || \
    (IR_RIGHT_INNER_BLACK_LEVEL != 0 && IR_RIGHT_INNER_BLACK_LEVEL != 1) || \
    (IR_RIGHT_OUTER_BLACK_LEVEL != 0 && IR_RIGHT_OUTER_BLACK_LEVEL != 1)
#error Black levels must be 0 or 1
#endif
#if LINE_SLOW_SPEED < 0 || LINE_SLOW_SPEED > LINE_BASE_SPEED || \
    LINE_BASE_SPEED > LINE_FAST_SPEED || LINE_FAST_SPEED > 100
#error Speeds must satisfy 0 <= slow <= base <= fast <= 100
#endif

#if LINE_UART_LOG_ENABLED
#ifndef HAL_UART_MODULE_ENABLED
#error Configure USART1 in CubeMX before enabling UART logging
#endif
#include <stdio.h>
extern UART_HandleTypeDef huart1;
#endif

/* Kept in memory for debugger inspection even without a UART. Left to right. */
volatile uint8_t line_raw[4];
volatile uint8_t black[4];
volatile int line_left;
volatile int line_right;
const char * volatile line_action = "OBSERVE";
static uint32_t started_at;
static uint32_t last_control;
#if LINE_UART_LOG_ENABLED
static uint32_t last_log;
static uint32_t tx_started;
static char message[192]; /* Persistent until the TX interrupt completes. */
volatile uint32_t line_uart_failures;
static uint8_t banner_sent;
#endif

void LineFollow_Init(void)
{
  Car_Stop();
  line_left = 0;
  line_right = 0;
  started_at = HAL_GetTick();
  last_control = started_at - LINE_CONTROL_MS;
}

void LineFollow_Update(bool tracking)
{
  uint32_t now = HAL_GetTick();
  if ((uint32_t)(now - last_control) < LINE_CONTROL_MS) return;
  last_control = now;

  line_raw[0] = (HAL_GPIO_ReadPin(IR_LEFT_OUTER_GPIO_Port, IR_LEFT_OUTER_Pin) == GPIO_PIN_SET);
  line_raw[1] = (HAL_GPIO_ReadPin(IR_LEFT_INNER_GPIO_Port, IR_LEFT_INNER_Pin) == GPIO_PIN_SET);
  line_raw[2] = (HAL_GPIO_ReadPin(IR_RIGHT_INNER_GPIO_Port, IR_RIGHT_INNER_Pin) == GPIO_PIN_SET);
  line_raw[3] = (HAL_GPIO_ReadPin(IR_RIGHT_OUTER_GPIO_Port, IR_RIGHT_OUTER_Pin) == GPIO_PIN_SET);
  black[0] = (line_raw[0] == IR_LEFT_OUTER_BLACK_LEVEL);
  black[1] = (line_raw[1] == IR_LEFT_INNER_BLACK_LEVEL);
  black[2] = (line_raw[2] == IR_RIGHT_INNER_BLACK_LEVEL);
  black[3] = (line_raw[3] == IR_RIGHT_OUTER_BLACK_LEVEL);

  int left = 0;
  int right = 0;
  const char *action;
  if (!tracking)
    action = "OBSERVE";
  else if ((uint32_t)(now - started_at) < LINE_STARTUP_MS)
    action = "WAIT";
  else
  {
    unsigned pattern = (black[0] << 3) | (black[1] << 2) | (black[2] << 1) | black[3];
    switch (pattern)
    {
      case 0x6: left = LINE_BASE_SPEED; right = LINE_BASE_SPEED; action = "STRAIGHT"; break;
      case 0x4:
      case 0xC: left = LINE_SLOW_SPEED; right = LINE_FAST_SPEED; action = "LEFT"; break;
      case 0x8: right = LINE_FAST_SPEED; action = "LEFT_HARD"; break;
      case 0x2:
      case 0x3: left = LINE_FAST_SPEED; right = LINE_SLOW_SPEED; action = "RIGHT"; break;
      case 0x1: left = LINE_FAST_SPEED; action = "RIGHT_HARD"; break;
      case 0x0: action = "LOST"; break;
      case 0xF: action = "WIDE_CROSS"; break;
      default: action = "UNCLEAR"; break;
    }
  }
  if (tracking)
  {
    if (left == 0 && right == 0) Car_Stop();
    else Car_SetSpeed(left, right);
  }
  line_left = left;
  line_right = right;
  line_action = action;
}

void LineFollow_LogUpdate(bool tracking)
{
#if LINE_UART_LOG_ENABLED
  uint32_t now = HAL_GetTick();
  if (huart1.gState != HAL_UART_STATE_READY)
  {
    if ((uint32_t)(now - tx_started) >= 50U)
    {
      if (HAL_UART_AbortTransmit(&huart1) != HAL_OK) line_uart_failures++;
      line_uart_failures++;
    }
    return; /* Drop this opportunity; never wait for UART. */
  }
  int length;
  const char *mode = tracking ? "FOLLOW" : "OBSERVE";
  if (!banner_sent)
  {
    banner_sent = 1;
    length = snprintf(message, sizeof(message),
        "firmware=MotorTest, mode=%s, black_levels=%u%u%u%u, speed_units=command_percent_not_measured\r\n",
        mode, IR_LEFT_OUTER_BLACK_LEVEL, IR_LEFT_INNER_BLACK_LEVEL,
        IR_RIGHT_INNER_BLACK_LEVEL, IR_RIGHT_OUTER_BLACK_LEVEL);
  }
  else if ((uint32_t)(now - last_log) >= LINE_LOG_MS)
  {
    last_log = now;
    extern volatile int car_left_cmd, car_right_cmd;
    length = snprintf(message, sizeof(message),
        "t_ms=%lu, mode=%s, raw=%u%u%u%u, black=%u%u%u%u, action=%s, left_cmd=%d, right_cmd=%d\r\n",
        (unsigned long)now, mode,
        (unsigned)line_raw[0], (unsigned)line_raw[1], (unsigned)line_raw[2], (unsigned)line_raw[3],
        (unsigned)black[0], (unsigned)black[1], (unsigned)black[2], (unsigned)black[3],
        line_action, car_left_cmd, car_right_cmd);
  }
  else return;
  if (length > 0 && length < (int)sizeof(message))
  {
    tx_started = now;
    if (HAL_UART_Transmit_IT(&huart1, (uint8_t *)message, (uint16_t)length) != HAL_OK)
      line_uart_failures++; /* No retry loop, no motor side effects. */
  }
  else line_uart_failures++;
#else
  (void)tracking;
#endif
}
