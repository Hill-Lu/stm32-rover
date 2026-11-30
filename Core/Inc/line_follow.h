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
#define LINE_BASE_SPEED         45
#define LINE_LIGHT_INNER_SPEED  40
#define LINE_LIGHT_OUTER_SPEED  50
#define LINE_MEDIUM_INNER_SPEED 30
#define LINE_MEDIUM_OUTER_SPEED 55
#define LINE_HARD_OUTER_SPEED   55
#define LINE_SEARCH_INNER_SPEED 25
#define LINE_SEARCH_OUTER_SPEED 40
#define LINE_UNCLEAR_SPEED_PCT  75
#define LINE_UNCLEAR_MS         30U
#define LINE_LOST_MS            80U
#define LINE_CONTROL_MS         10U
#define LINE_STARTUP_MS         3000U
#define LINE_LOG_MS             200U

/* Set to 0 to disable all diagnostic output; control behavior is unchanged. */
#define LINE_UART_LOG_ENABLED 1

void LineFollow_Init(void);
void LineFollow_Update(bool tracking);
void LineFollow_LogUpdate(bool tracking);

#endif
