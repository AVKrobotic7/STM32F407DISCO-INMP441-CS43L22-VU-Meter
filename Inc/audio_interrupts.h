/* USER CODE BEGIN Header */
/**
  * @file    audio_interrupts.h
  * @brief   Інтерфейсний міст між апаратними векторами HAL та задачами FreeRTOS
  * @author  AVKrobotics
  * @date    2026-06-16
  */
/* USER CODE END Header */

#ifndef __AUDIO_INTERRUPTS_H
#define __AUDIO_INTERRUPTS_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx_hal.h"
#include "cmsis_os2.h"

/* Системні константи сигнальних бітів FreeRTOS */
#define AUDIO_FLAG_MIC_HALF  0x01
#define AUDIO_FLAG_MIC_FULL  0x02

/* Зовнішнє посилання на дескриптор Задачі 1 (Живий мікрофон) */
extern osThreadId_t MicTaskHandle;

#ifdef __cplusplus
}
#endif

#endif /* __AUDIO_INTERRUPTS_H */
