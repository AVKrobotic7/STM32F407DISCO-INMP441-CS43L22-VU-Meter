//AVKrobotics 16 06 2026
// AVKrobotics 2026 06 16 - DIAGNOSTIC AUDIO PLAYER HEADER
#ifndef __AUDIO_LOOPBACK_H
#define __AUDIO_LOOPBACK_H

#include "main.h"
#include "cmsis_os2.h"

// Експортуємо дескриптор Задачі 0 для системного моніторингу ядра ОС
extern osThreadId_t DiagAudioTaskHandle;

/**
 * @brief  Реєстрація та запуск Задачі 0 (Діагностичний плеєр мелодії) у FreeRTOS.
 *         Створює потік з НАЙНИЖЧИМ пріоритетом (osPriorityLow) для спокійної ініціалізації ТФТ.
 */
void AudioTask_Register(void);

/**
 * @brief  Головна функція потоку відтворення 7 нот діагностики.
 */
void vDiagAudioTask(void *argument);

/**
 * @brief  Глобальна ініціалізація аудіокодека CS43L22 (відкрита для лінкера).
 */
void CS43L22_Local_Init(void);

/**
 * @brief  Генератор меандру нот До-мажорної гами під сітку 48 кГц.
 */
/* Знайдіть і виправте цей рядок у файлі audio_loopback.h */
void Generate_Fast_Tone(int16_t *pDst, uint32_t note_index, uint32_t samples_count);


#endif // __AUDIO_LOOPBACK_H
