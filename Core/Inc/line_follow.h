#ifndef LINE_FOLLOW_H
#define LINE_FOLLOW_H
#include <stdint.h>

#include <stdbool.h>

/* UNVERIFIED defaults: measure each DO over black, then set 0 or 1. */
#define IR_LEFT_OUTER_BLACK_LEVEL  1
#define IR_LEFT_INNER_BLACK_LEVEL  1
#define IR_RIGHT_INNER_BLACK_LEVEL 1
#define IR_RIGHT_OUTER_BLACK_LEVEL 1

/* Forward duty percentages; minimum starting duty must be measured. */
#define LINE_BASE_SPEED  50
#define LINE_SLOW_SPEED  45
#define LINE_FAST_SPEED  55
#define LINE_CONTROL_MS  10U
#define LINE_STARTUP_MS  3000U
#define LINE_LOG_MS      200U

/* Set to 0 to disable all diagnostic output; control behavior is unchanged. */
#define LINE_UART_LOG_ENABLED 1

void LineFollow_Init(void);
void LineFollow_Update(bool tracking);
void LineFollow_LogUpdate(bool tracking);

#endif
