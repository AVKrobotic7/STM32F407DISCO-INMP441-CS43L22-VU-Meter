// AVKrobotics 2026 - MULTITASKING AUDIO/GRAPHICS CONVEYER CONFIGURATION
// AVKrobotics 2026 - MODULAR TRANSMITTER & GRAPHICS ENGINE TARGET
#ifndef __RTOS_TASKS_H
#define __RTOS_TASKS_H

#include "main.h"
#include "cmsis_os2.h"

// Розмір половини PDM буфера (зчитуємо по 16-біт)
#define PDM_HALF_BUF_SIZE   256
#define PDM_FULL_BUF_SIZE   (PDM_HALF_BUF_SIZE * 2)
// При децимації OSR=64 кожні 64 біти PDM (4 слова по 16-біт) стають 1 сэмплом PCM
#define PCM_BUF_SIZE        (PDM_HALF_BUF_SIZE / 4)

// Оптимізація пакету для оптоволокна
#define PACKET_MULTIPLIER   4

// Експорт глобальних об'єктів FreeRTOS
extern osThreadId_t MicTaskHandle;
extern osThreadId_t DisplayTaskHandle;
extern osThreadId_t NetTaskHandle;

extern osMessageQueueId_t audioDiagQueueHandle;
extern osMessageQueueId_t audioNetQueueHandle;

// Прототипи функцій
void StartAudioPipeline(void);
void vMicTask(void *argument);
void vDisplayTask(void *argument);
void vNetTask(void *argument);

#endif /* __RTOS_TASKS_H */
