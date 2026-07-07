#ifndef _TELEMETRY_H_
#define _TELEMETRY_H_

#include "lq_include.h"

void Telemetry_Init(void);
void Telemetry_PollCommands(void);
void Telemetry_Task(void);
void Telemetry_SendImageTask(void);

#endif
