#ifndef REMOTE_CONTROL_H
#define REMOTE_CONTROL_H

#include <stdbool.h>

void RemoteControl_Init(void);
/* Service USART3 commands and return true while automatic tracking is active. */
bool RemoteControl_Update(void);

#endif
