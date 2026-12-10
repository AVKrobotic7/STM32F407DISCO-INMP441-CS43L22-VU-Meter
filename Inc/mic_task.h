// AVKrobotics 2026 06 16 - INDEPENDENT MICROPHONE TASK HEADER
#ifndef __MIC_TASK_H
#define __MIC_TASK_H

#include "stm32f4xx_hal.h"
#include "cmsis_os2.h"

// Зовнішній дескриптор Задачі 1 для можливого моніторингу або міжзадачного зв'язку
extern osThreadId_t MicTaskHandle;

/**
  * @brief  Реєстрація та запуск Головної задачі мікрофона (Задача 1) у FreeRTOS.
  *         Створює потік з НАЙВИЩИМ пріоритетом (osPriorityHigh) та стеком 4КБ.
  * @param  None
  * @retval None
  */
void MicTask_Register(void);

/**
  * @brief  Головний робочий двигун конвеєра реального часу для мікрофона.
  *         Чекає прапорців DMA, робить децимацію, фільтрує смугу 100-1000 Гц
  *         і шле рівні на екран.
  * @param  argument: Покажчик на системні параметри ОС (зазвичай NULL)
  * @retval None
  */
void vMicTask(void *argument);

#endif /* __MIC_TASK_H */
