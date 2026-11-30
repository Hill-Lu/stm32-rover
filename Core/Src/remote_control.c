#include "main.h"
#include "line_follow.h"
#include "remote_control.h"

#include <string.h>

#define MANUAL_DRIVE_SPEED 65
#define MANUAL_TIMEOUT_MS 500U
#define COMMAND_QUEUE_SIZE 32U

static enum { STANDBY, MANUAL, AUTO } mode = STANDBY;
static bool manual_moving;
static uint32_t last_direction_at;

/* The ISR publishes complete commands. The main loop alone controls motors. */
static volatile char commands[COMMAND_QUEUE_SIZE];
static volatile uint8_t command_write;
static volatile uint8_t command_read;
static volatile uint32_t remote_rx_dropped;

/* The main loop queues whole replies and feeds TX a byte when ready. */
static uint8_t tx_queue[256];
static uint8_t tx_write;
static uint8_t tx_read;
static volatile uint32_t remote_tx_dropped;

void RemoteControl_Init(void)
{
  HAL_NVIC_SetPriority(USART3_IRQn, 2, 0);
  HAL_NVIC_EnableIRQ(USART3_IRQn);
  SET_BIT(USART3->CR1, USART_CR1_RXNEIE);
}

static void QueueCommand(char command)
{
  uint8_t next = (command_write + 1U) % COMMAND_QUEUE_SIZE;
  if (next == command_read)
  {
    remote_rx_dropped++;
    return;
  }
  commands[command_write] = command;
  command_write = next;
}

void USART3_IRQHandler(void)
{
  static uint8_t line[16];
  static size_t length;
  /* A damaged line is discarded through LF. The error identifies the cause. */
  static char line_error;

  const uint32_t errors = USART_SR_ORE | USART_SR_FE | USART_SR_NE | USART_SR_PE;
  uint32_t status = USART3->SR;
  if (!(status & (USART_SR_RXNE | errors))) return;
  /* On STM32F1, reading SR followed by DR clears RXNE and receive errors. */
  uint8_t byte = (uint8_t)USART3->DR;
  if (status & errors)
  {
    line_error = '!';
    return;
  }

  if (byte == '\n')
  {
    if (line_error)
      QueueCommand(line_error);
    else
    {
      if (length && line[length - 1U] == '\r') length--;
      if (length == 1 && line[0] != 0 && strchr("FBLRSMT", line[0]))
        QueueCommand((char)line[0]);
      else if (length == 4 && memcmp(line, "PING", 4) == 0)
        QueueCommand('P');
      else if (length)
        QueueCommand('?');
    }
    length = 0;
    line_error = 0;
  }
  else if (!line_error)
  {
    if (length < sizeof(line)) line[length++] = byte;
    else line_error = '?';
  }
}

static void QueueReply(const char *reply)
{
  size_t length = strlen(reply);
  uint8_t available = (uint8_t)(tx_read - tx_write - 1U);
  if (length > available)
  {
    remote_tx_dropped++;
    return;
  }
  while (*reply) tx_queue[tx_write++] = (uint8_t)*reply++;
}

static const char *HandleCommand(char command)
{
  switch (command)
  {
    case 'P': return "PONG\r\n";
    case '!': return "ERR UART\r\n";
    case '?': return "ERR COMMAND\r\n";
    case 'S':
      mode = STANDBY;
      manual_moving = false;
      Car_Stop();
      return "OK STANDBY\r\n";
    case 'M':
      mode = MANUAL;
      manual_moving = false;
      Car_Stop();
      return "OK MANUAL\r\n";
    case 'T':
      if (mode != AUTO)
      {
        manual_moving = false;
        LineFollow_Init(); /* Stop and start the existing tracking delay. */
        mode = AUTO;
      }
      return "OK AUTO\r\n";
    default: break;
  }

  if (mode == STANDBY) return "ERR STANDBY\r\n";
  if (mode == AUTO) return "ERR AUTO\r\n";

  const char *reply;
  switch (command)
  {
    case 'F': Car_SetSpeed(MANUAL_DRIVE_SPEED, MANUAL_DRIVE_SPEED); reply = "OK F\r\n"; break;
    case 'B': Car_SetSpeed(-MANUAL_DRIVE_SPEED, -MANUAL_DRIVE_SPEED); reply = "OK B\r\n"; break;
    case 'L': Car_SetSpeed(0, MANUAL_DRIVE_SPEED); reply = "OK L\r\n"; break;
    case 'R': Car_SetSpeed(MANUAL_DRIVE_SPEED, 0); reply = "OK R\r\n"; break;
    default: return "ERR COMMAND\r\n";
  }
  last_direction_at = HAL_GetTick();
  manual_moving = true;
  return reply;
}

bool RemoteControl_Update(void)
{
  /* Process the available batch before allowing any automatic motor update. */
  uint8_t end = command_write;
  while (command_read != end)
  {
    char command = commands[command_read];
    command_read = (command_read + 1U) % COMMAND_QUEUE_SIZE;
    QueueReply(HandleCommand(command));
  }

  if (mode == MANUAL && manual_moving &&
      (uint32_t)(HAL_GetTick() - last_direction_at) >= MANUAL_TIMEOUT_MS)
  {
    Car_Stop();
    manual_moving = false;
  }

  if (tx_read != tx_write && (USART3->SR & USART_SR_TXE))
    USART3->DR = tx_queue[tx_read++];

  return mode == AUTO;
}
