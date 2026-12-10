//AVKrobotics 2026 06 16

// Core/Src/display_task.c
// Core/Src/display_task.c

#include "display_task.h"
#include "ili9341.h"
#include "main.h"
#include "cmsis_os2.h"
#include <stdio.h>

#define BLACK   ILI9341_BLACK
#define WHITE   ILI9341_WHITE
#define YELLOW  ILI9341_YELLOW
#define GREEN   ILI9341_GREEN
#define BLUE    ILI9341_BLUE
#define RED     ILI9341_RED

extern osThreadId_t DisplayTaskHandle;
osMessageQueueId_t displayQueueHandle = NULL;

/**
  * @brief  Задача дисплея, що виконується СУВОРO у свій відпущений час
  *         Приоритет: BelowNormal (Нижче ніж у звуку та мікрофона!)
  */
void vDisplayTask(void *argument) {
    // Маркер старту графічного потоку
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_SET);
    osDelay(100);

    // Ініціалізація екрана (використовує адаптований під RTOS розумний сон)
    ILI9341_Init();
    ILI9341_SetRotation(3); // Альбомна орієнтація
    ILI9341_FillScreen(BLACK);
    
    // Отрисовка статичного тексту (Один раз при старті)
    ILI9341_Fast_WriteString(20, 20,  "AUDIO SYSTEM NODE", Font_8x12, YELLOW, BLACK);
    ILI9341_Fast_WriteString(20, 50,  "STATUS  :",          Font_8x12, WHITE,  BLACK);
    ILI9341_Fast_WriteString(20, 80,  "FREQ/IN :",          Font_8x12, WHITE,  BLACK);
    ILI9341_Fast_WriteString(20, 110, "PARAM   :",          Font_8x12, WHITE,  BLACK);

    // Рамка індикатора рівня звуку
    ILI9341_FillRectangle(28, 180, 264, 1,  WHITE);
    ILI9341_FillRectangle(28, 200, 264, 1,  WHITE);
    ILI9341_FillRectangle(28, 180, 1,   21, WHITE);
    ILI9341_FillRectangle(292, 180, 1,  21, WHITE);

    DisplayMsg_t msgContext;
    msgContext.noteIndex = 0; msgContext.frequency = 0.0f; msgContext.duration = 0; msgContext.volumeLevel = 0;

    char textBuffer[16];
    uint16_t last_width = 4;
    uint8_t  last_displayed_mode = 0;

    // Налаштування таймінгу під плавні 25 FPS (40 мс)
    uint32_t ticksToWait = (40 * osKernelGetTickFreq()) / 1000;
    uint32_t xLastWakeTime = osKernelGetTickCount();

    while(1) {
        // Червоний LED горить, коли графіка спить, чекаючи свій квант часу
        HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_SET);

        xLastWakeTime += ticksToWait;
        osDelayUntil(xLastWakeTime); // Задача повністю засинає, віддаючи 100% CPU звуку

        // Синій LED спалахує — настав відпущений час для обновлення екрана
        HAL_GPIO_WritePin(GPIOD, GPIO_PIN_15, GPIO_PIN_SET);
        HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_RESET);

        // ОЧИЩЕННЯ ХВОСТА ЧЕРГИ: Беремо строго останній актуальний кадр від мікрофона
        DisplayMsg_t tempMsg;
        uint8_t has_data = 0;
        while (osMessageQueueGet(displayQueueHandle, &tempMsg, NULL, 0) == osOK) {
            msgContext = tempMsg;
            has_data = 1;
        }

        if (!has_data) {
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_15, GPIO_PIN_RESET);
            continue;
        }

        // --- ОБРОБКА РЕЖИМІВ ТА ВСТАВКА КВАНТУВАННЯ ЧАСУ ---

        if (msgContext.noteIndex == 999) { // РЕЖИМ Б: МІКРОФОН
            ILI9341_Fast_WriteString(110, 50,  "MIC IN  ", Font_8x12, GREEN, BLACK);
            ILI9341_Fast_WriteString(110, 80,  "LIVE RX ", Font_8x12, BLUE, BLACK);
            ILI9341_Fast_WriteString(110, 110, "LOOPBACK", Font_8x12, WHITE, BLACK);

            if (last_displayed_mode != 2) {
                ILI9341_Fast_WriteString(30, 160, "BAND 100-1000 HZ", Font_8x12, GREEN, BLACK);
                last_displayed_mode = 2;
            }

            // Розрахунок та покрокове малювання VU-метра
            uint16_t current_width = (msgContext.volumeLevel * 260) / 100;
            if (current_width < 4) current_width = 4;
            if (current_width > 260) current_width = 260;

            if (current_width > last_width) {
                ILI9341_FillRectangle(29 + last_width, 182, current_width - last_width, 18, GREEN);
            } else if (current_width < last_width) {
                ILI9341_FillRectangle(29 + current_width, 182, last_width - current_width, 18, BLACK);
            }
            last_width = current_width;

            // КВАНТУВАННЯ: Одразу після важкого малювання бару поступаємося чергою звуку!
            osThreadYield();
        }
        else { // РЕЖИМ В: ПЛЕЄР МЕЛОДІЙ
            snprintf(textBuffer, sizeof(textBuffer), "NOTE %03d", (int)(msgContext.noteIndex + 1));
            ILI9341_Fast_WriteString(110, 50, textBuffer, Font_8x12, GREEN, BLACK);

            // Поступаємося процесором між виводами рядків тексту
            osThreadYield();

            if (msgContext.frequency > 0.0f) {
                snprintf(textBuffer, sizeof(textBuffer), "%4.1f HZ", msgContext.frequency);
                ILI9341_Fast_WriteString(110, 80, textBuffer, Font_8x12, BLUE, BLACK);
            } else {
                ILI9341_Fast_WriteString(110, 80, "PAUSE   ", Font_8x12, RED, BLACK);
            }

            osThreadYield();

            snprintf(textBuffer, sizeof(textBuffer), "%4d MS ", (int)msgContext.duration);
            ILI9341_Fast_WriteString(110, 110, textBuffer, Font_8x12, WHITE, BLACK);

            if (last_displayed_mode != 0) {
                ILI9341_Fast_WriteString(30, 160, "DIAGNOSTIC TEST ", Font_8x12, YELLOW, BLACK);
                ILI9341_FillRectangle(29 + 4, 182, 260 - 4, 18, BLACK);
                last_displayed_mode = 0;
                last_width = 4;
            }
        }

        HAL_GPIO_WritePin(GPIOD, GPIO_PIN_15, GPIO_PIN_RESET); // Кадр успішно виведено
    }
}

void DisplayTask_Register(void) {
    if (displayQueueHandle == NULL) {
        displayQueueHandle = osMessageQueueNew(16, sizeof(DisplayMsg_t), NULL);
    }

    const osThreadAttr_t displayTask_attributes = {
        .name = "DisplayTask",
        .stack_size = 4096,
        // КРИТИЧНО: Ставимо пріоритет BELOW NORMAL. Графіка малюється СТРОГО у вільний від звуку час!
        .priority = (osPriority_t) osPriorityBelowNormal,
    };

    if (DisplayTaskHandle == NULL) {
        DisplayTaskHandle = osThreadNew(vDisplayTask, NULL, &displayTask_attributes);
    }
}
