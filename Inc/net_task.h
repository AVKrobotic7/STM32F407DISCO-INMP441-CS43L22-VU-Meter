// AVKrobotics 2026 - OPTICAL FIBER NETWORK TASK
#ifndef __NET_TASK_H
#define __NET_TASK_H

#include "main.h"
#include "cmsis_os2.h"

// Дескриптор задачі оптики
extern osThreadId_t NetTaskHandle;
// Глобальний дескриптор мережевої черги звуку
extern osMessageQueueId_t audioNetQueueHandle;

void NetTask_Register(void);
void vNetTask(void *argument);

#endif /* __NET_TASK_H */
