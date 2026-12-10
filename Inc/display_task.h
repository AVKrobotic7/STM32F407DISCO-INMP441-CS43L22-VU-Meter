//AVKrobotics 20260603

// AVKrobotics 2026 06 14 - FINAL MODULAR DISPLAY CONFIGURATION
#ifndef __DISPLAY_TASK_H
#define __DISPLAY_TASK_H

#include "main.h"         // Додано для базових дефінішів STM32 HAL
#include "cmsis_os2.h"


//osMessageQueueId_t displayQueueHandle = NULL; // Реальне створення комірки пам'яті
extern osMessageQueueId_t displayQueueHandle;
/**
 * @brief Фінальна структура обміну даними між потоками аудіо/мікрофона та дисплея
 */
typedef struct {
    float    frequency;     // Частота ноти
    uint32_t duration;      // Тривалість в мс
    uint32_t noteIndex;     // Номер ноти або режим (999 - мікрофон, 888 - тест, 777 - запис USB)
    uint8_t  volumeLevel;   // Рівень гучності звуку (0..100) для прямокутника
} DisplayMsg_t;

// Експорт глобальних об'єктів для взаємодії між модулями
extern osMessageQueueId_t displayQueueHandle;
extern osThreadId_t DisplayTaskHandle; // ВИПРАВЛЕНО: Додано extern для коректної лінковки у файлі rtos_tasks.c та main.c

/**
 * @brief Функція зовнішньої реєстрації задачі в системі FreeRTOS
 */
void DisplayTask_Register(void);

#endif // __DISPLAY_TASK_H
