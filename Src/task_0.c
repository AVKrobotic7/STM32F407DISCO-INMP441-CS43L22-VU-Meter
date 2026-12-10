/* USER CODE BEGIN Header */
/**
  * @file    task_0.c
  * @brief   Реалізація автономного тесту заліза (Етап 0 - Діагностика)
  * AVKrobotics 2026 06 16
  */
/* USER CODE END Header */

/* USER CODE BEGIN Header */
/**
  * @file    task_0.c
  * @brief   Реалізація автономного тесту заліза на чистих програмних затримках NOP
  * @author  AVKrobotics
  * @date    2026-06-16
  */
/* USER CODE END Header */

#include "task_0.h"
#include "ili9341.h"
#include "fonts.h"

//static void Display_Software_Delay_ms(uint32_t ms) {
//    volatile uint32_t count = ms * 35000;
//    while (count--) { __asm volatile("nop"); }
//}

void Run_Display_Only_Diagnostic_Test(void) {
    // Вмикаємо Зелений світлодіод — маркер початку тесту екрану
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_SET);

    // 1. Повна автономна ініціалізація екрану через швидкісний SPI
    ILI9341_Init();
    ILI9341_SetRotation(3);

    // ====================================================================
    // ТЕСТ МАТРИЦІ: Послідовна швидка зміна кольорів екрана (RGB Тест)
    // ====================================================================

    // А. Заливка ЧЕРВОНИМ кольором (0xF800) на 400 мілісекунд
    //ILI9341_FillScreen(0xF800);
    //volatile uint32_t delay_rgb = 400 * 35000;
    //while (delay_rgb--) { __asm volatile("nop"); }

    // Б. Заливка ЗЕЛЕНИМ кольором (0x07E0) на 400 мілісекунд
    //ILI9341_FillScreen(0x07E0);
    //delay_rgb = 400 * 35000;
    //while (delay_rgb--) { __asm volatile("nop"); }

    // В. Заливка СИНІМ кольором (0x001F) на 400 мілісекунд
    //ILI9341_FillScreen(0x001F);
    //delay_rgb = 400 * 35000;
    //while (delay_rgb--) { __asm volatile("nop"); }

    // ====================================================================
    // ВИВІД СТАТИЧНОГО РОБОЧОГО ІНТЕРФЕЙСУ (Перехід на Чорне тло)
    // ====================================================================
    ILI9341_FillScreen(ILI9341_BLACK);

    // Вивід текстових даних (Жовтий, Білий, Синій)
    ILI9341_Fast_WriteString(20, 20,  "AUDIO SYSTEM NODE", Font_8x12, ILI9341_YELLOW, ILI9341_BLACK);
    ILI9341_Fast_WriteString(20, 50,  "STATUS  : DIAGNOSTIC", Font_8x12, ILI9341_WHITE,  ILI9341_BLACK);
    ILI9341_Fast_WriteString(20, 80,  "FREQ/IN : 100.0 HZ", Font_8x12, ILI9341_BLUE,   ILI9341_BLACK);
    ILI9341_Fast_WriteString(20, 110, "PARAM   : DISPLAY OK", Font_8x12, ILI9341_WHITE,  ILI9341_BLACK);

    // Малюємо білу рамку індикатора рівня звуку внизу екрана
    ILI9341_FillRectangle(28, 180, 264, 1,  ILI9341_WHITE);
    ILI9341_FillRectangle(28, 200, 264, 1,  ILI9341_WHITE);
    ILI9341_FillRectangle(28, 180, 1,   21, ILI9341_WHITE);
    ILI9341_FillRectangle(292, 180, 1,  21, ILI9341_WHITE);
    
    // Малюємо зелену смужку рівня гучності всередині рамки (Тестові 50%)
    ILI9341_FillRectangle(29, 182, 130, 18, ILI9341_GREEN);

    // Кінцева фіксація картинки на екрані перед виходом до FreeRTOS (1.5 секунди)
    volatile uint32_t count = 1500 * 35000;
    while (count--) { __asm volatile("nop"); }

    // Гасимо зелений світлодіод — автономна діагностика дисплея успішно завершена
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_RESET);
}
