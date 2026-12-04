#ifndef TASK_H
#define TASK_H
#include "FreeRTOS.h"
#define taskENTER_CRITICAL() ((void)0)
#define taskEXIT_CRITICAL() ((void)0)
TickType_t xTaskGetTickCount(void);
void vTaskDelay(TickType_t ticks);
#endif
