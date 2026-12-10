//AVKrobotics 16 06 2026

/// ============================================================================
// Core/Src/ili9341.c - ЛИСТ 1 ІЗ 3 (Нова карта: Порт D) - ВИПРАВЛЕНО ПІД RTOS
// ============================================================================
#include "main.h"        // Нативні дефініції CubeMX першими
#include "ili9341.h"     // Заголовочний файл екрана
#include "fonts.h"
#include <stdlib.h>      // Для роботи функції abs()
#include "cmsis_os2.h"   // ОБОВ'ЯЗКОВО: Для перевірки стану ядра та системного сну

// Геометричні параметри орієнтації екрану
uint16_t ILI9341_Width  = ILI9341_WIDTH;
uint16_t ILI9341_Height = ILI9341_HEIGHT;

/**
  * @brief  Розумна локальна затримка: засинає через ОС, якщо планувальник запущено,
  *         або крутить NOP-цикли на Етапі 0 (до старту FreeRTOS).
  */
void ILI9341_Local_Software_Delay_ms(uint32_t ms) {
    if (osKernelGetState() == osKernelRunning) {
        osDelay(ms); // CMSIS-OS v2 принимает тики напрямую (при 1000 Гц это и есть миллисекунды)
    } else {
        volatile uint32_t count = ms * 35000;
        while (count--) {
            __asm volatile("nop");
        }
    }
}


/**
  * @brief  УЛЬТРА-ШВИДКИЙ АТОМАРНИЙ Bit-Banging вистріл байта через регістр GPIOE->BSRR
  *         Захищений від переривань FreeRTOS для збереження мікро-таймінгів на 168 МГц.
  */
static void ILI9341_Software_SPI_Send(uint8_t data) {
    // ВХОДИМО В КРИТИЧНУ СЕКЦІЮ: Тимчасово забороняємо перемикання тасок (~3 мкс)
    uint32_t primask_bit = __get_PRIMASK();
    __disable_irq();

    for (uint8_t i = 0; i < 8; i++) {

        // 1. Виставляємо біт даних на лінію MOSI (Пін PE4) через регістр BSRR
        if (data & 0x80) {
            GPIOE->BSRR = GPIO_PIN_4; // Атомарно в 1 (High)
        } else {
            GPIOE->BSRR = (uint32_t)GPIO_PIN_4 << 16; // Атомарно в 0 (Low)
        }

        // 2. Смикаємо лінію тактування SCK (Пін PE2) в 0
        GPIOE->BSRR = (uint32_t)GPIO_PIN_2 << 16;

        // Мінімальна програмна пауза для стабілізації фронту сигналу на 168 МГц
        for(volatile uint32_t delay = 0; delay < 10; delay++) {
            __asm volatile("nop");
        }

        // 3. Смикаємо лінію тактування SCK (Пін PE2) in 1 (Фіксація біта екраном)
        GPIOE->BSRR = GPIO_PIN_2;

        for(volatile uint32_t delay = 0; delay < 10; delay++) {
            __asm volatile("nop");
        }

        // 4. Зсуваємо байт для обробки наступного розряду
        data <<= 1;
    }

    // ВИХОДИМО З КРИТИЧНОЇ СЕКЦІЇ: Повертаємо FreeRTOS право керувати контекстом
    if (!primask_bit) {
        __enable_irq();
    }
}

/**
  * @brief  Відправка команди (PD3 = LCD_DC -> CMD, PD0 = LCD_CS -> ACTIVE)
  */
void ILI9341_WriteCommand(uint8_t cmd) {
    // DC в 0 (Команда) -> PD3,  CS в 0 (Активний) -> PD0
    GPIOD->BSRR = ((uint32_t)GPIO_PIN_3 << 16) | ((uint32_t)GPIO_PIN_0 << 16);

    for(volatile uint32_t d = 0; d < 10; d++) { __asm volatile("nop"); }

    ILI9341_Software_SPI_Send(cmd);

    for(volatile uint32_t d = 0; d < 5; d++) { __asm volatile("nop"); }
    GPIOD->BSRR = GPIO_PIN_0; // CS в 1 (Неактивний) -> PD0
}

/**
  * @brief  Відправка даних (PD3 = LCD_DC -> DATA, PD0 = LCD_CS -> ACTIVE)
  */
void ILI9341_WriteData(uint8_t data) {
    // DC в 1 (Дані) -> PD3,  CS в 0 (Активний) -> PD0
    GPIOD->BSRR = GPIO_PIN_3 | ((uint32_t)GPIO_PIN_0 << 16);

    for(volatile uint32_t d = 0; d < 10; d++) { __asm volatile("nop"); }

    ILI9341_Software_SPI_Send(data);

    for(volatile uint32_t d = 0; d < 5; d++) { __asm volatile("nop"); }
    GPIOD->BSRR = GPIO_PIN_0; // CS в 1 (Неактивний) -> PD0
}

/**
  * @brief  Встановлення вікна адресации координат графической памяти
  */
void ILI9341_SetAddressWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
    ILI9341_WriteCommand(0x2A);
    ILI9341_WriteData(x0 >> 8);   ILI9341_WriteData(x0 & 0xFF);
    ILI9341_WriteData(x1 >> 8);   ILI9341_WriteData(x1 & 0xFF);

    ILI9341_WriteCommand(0x2B);
    ILI9341_WriteData(y0 >> 8);   ILI9341_WriteData(y0 & 0xFF);
    ILI9341_WriteData(y1 >> 8);   ILI9341_WriteData(y1 & 0xFF);

    ILI9341_WriteCommand(0x2C);
}
// [КІНЕЦЬ ЛИСТА 1 - ПРИКЛЕЮЙТЕ ЛИСТ 2 НИЖЧЕ]
// ============================================================================
// Core/Src/ili9341.c - ЛИСТ 2 ІЗ 3 (Нова карта: Порт D)
// ============================================================================

/**
  * @brief  Повна конфігурація матриці. PD1 = LCD_RST (Reset)
  */
void ILI9341_Init(void) {
    // Вмикаємо Синій діод (PD15) на старт ініціалізації
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_15, GPIO_PIN_SET);

    // Апаратне скидання дисплея через швидкісний BSRR порту GPIOD (Пін PD1)
    GPIOD->BSRR = (uint32_t)GPIO_PIN_1 << 16; // RST -> Low (0V)
    ILI9341_Local_Software_Delay_ms(20);

    GPIOD->BSRR = GPIO_PIN_1;                 // RST -> High (3.3V)
    ILI9341_Local_Software_Delay_ms(120);

    ILI9341_WriteCommand(0x01); // Software Reset
    ILI9341_Local_Software_Delay_ms(10);

    ILI9341_WriteCommand(0x28); // Display OFF

    // Налаштування живлення та розгортки
    ILI9341_WriteCommand(0xCF); ILI9341_WriteData(0x00); ILI9341_WriteData(0xC1); ILI9341_WriteData(0x30);
    ILI9341_WriteCommand(0xED); ILI9341_WriteData(0x64); ILI9341_WriteData(0x03); ILI9341_WriteData(0X12); ILI9341_WriteData(0X81);
    ILI9341_WriteCommand(0xE8); ILI9341_WriteData(0x85); ILI9341_WriteData(0x00); ILI9341_WriteData(0x78);
    ILI9341_WriteCommand(0xCB); ILI9341_WriteData(0x39); ILI9341_WriteData(0x2C); ILI9341_WriteData(0x00); ILI9341_WriteData(0x34); ILI9341_WriteData(0x02);
    ILI9341_WriteCommand(0xF7); ILI9341_WriteData(0x20);
    ILI9341_WriteCommand(0xEA); ILI9341_WriteData(0x00); ILI9341_WriteData(0x00);

    ILI9341_WriteCommand(0xC0); // Power Control 1
    ILI9341_WriteData(0x23);
    ILI9341_WriteCommand(0xC1); // Power Control 2
    ILI9341_WriteData(0x10);
    ILI9341_WriteCommand(0xC5); // VCOM Control 1
    ILI9341_WriteData(0x3E);    ILI9341_WriteData(0x28);
    ILI9341_WriteCommand(0xC7); // VCOM Control 2
    ILI9341_WriteData(0x86);

    ILI9341_WriteCommand(0x36); // Memory Access Control (Орієнтація)
    ILI9341_WriteData(0x48);    // Портретна

    ILI9341_WriteCommand(0x3A); // Pixel Format Set
    ILI9341_WriteData(0x55);    // 16-bit / піксель (RGB565)

    ILI9341_WriteCommand(0xB1); // Frame Rate Control
    ILI9341_WriteData(0x00);    ILI9341_WriteData(0x18);
    ILI9341_WriteCommand(0xB6); // Display Function Control
    ILI9341_WriteData(0x08);    ILI9341_WriteData(0x82); ILI9341_WriteData(0x27);

    ILI9341_WriteCommand(0xF2); // 3Gamma Function Disable
    ILI9341_WriteData(0x00);
    ILI9341_WriteCommand(0x26); // Gamma Curve Selected
    ILI9341_WriteData(0x01);

    ILI9341_WriteCommand(0xE0); // Positive Gamma Correction
    ILI9341_WriteData(0x0F); ILI9341_WriteData(0x31); ILI9341_WriteData(0x2B); ILI9341_WriteData(0x0C); ILI9341_WriteData(0x0E); ILI9341_WriteData(0x08); ILI9341_WriteData(0x4E); ILI9341_WriteData(0xF1); ILI9341_WriteData(0x37); ILI9341_WriteData(0x07); ILI9341_WriteData(0x10); ILI9341_WriteData(0x03); ILI9341_WriteData(0x0E); ILI9341_WriteData(0x00);

    ILI9341_WriteCommand(0xE1); // Negative Gamma Correction
    ILI9341_WriteData(0x00); ILI9341_WriteData(0x0E); ILI9341_WriteData(0x14); ILI9341_WriteData(0x03); ILI9341_WriteData(0x11); ILI9341_WriteData(0x07); ILI9341_WriteData(0x31); ILI9341_WriteData(0xC1); ILI9341_WriteData(0x48); ILI9341_WriteData(0x08); ILI9341_WriteData(0x0F); ILI9341_WriteData(0x0C); ILI9341_WriteData(0x31); ILI9341_WriteData(0x36); ILI9341_WriteData(0x0F);

    ILI9341_WriteCommand(0x11); // Exit Sleep
    ILI9341_Local_Software_Delay_ms(120);

    ILI9341_WriteCommand(0x29); // Display ON

    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_15, GPIO_PIN_RESET); // Вимикаємо Синій
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_SET);   // Вмикаємо Зелений (Успіх!)
}

void ILI9341_SetRotation(uint8_t rotation) {
    ILI9341_WriteCommand(0x36);
    switch (rotation) {
        case 0: ILI9341_WriteData(0x48); ILI9341_Width = ILI9341_WIDTH;  ILI9341_Height = ILI9341_HEIGHT; break;
        case 1: ILI9341_WriteData(0x28); ILI9341_Width = ILI9341_HEIGHT; ILI9341_Height = ILI9341_WIDTH;  break;
        case 2: ILI9341_WriteData(0x88); ILI9341_Width = ILI9341_WIDTH;  ILI9341_Height = ILI9341_HEIGHT; break;
        case 3: ILI9341_WriteData(0xE8); ILI9341_Width = ILI9341_HEIGHT; ILI9341_Height = ILI9341_WIDTH;  break;
    }
}

// ============================================================================
// Core/Src/ili9341.c - ЛИСТ 3 ІЗ 3 (Нова карта: Порт D) - ВИПРАВЛЕНО ПІД RTOS
// ============================================================================
#include "cmsis_os2.h" // Для доступу до функції osThreadYield()

void ILI9341_FillRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
    if (x >= ILI9341_Width || y >= ILI9341_Height) return;
    if ((x + w) > ILI9341_Width)  w = ILI9341_Width - x;
    if ((y + h) > ILI9341_Height) h = ILI9341_Height - y;

    ILI9341_SetAddressWindow(x, y, x + w - 1, y + h - 1);

    GPIOD->BSRR = GPIO_PIN_3 | ((uint32_t)GPIO_PIN_0 << 16); // DC -> DATA (PD3=1), CS -> ACTIVE (PD0=0)

    uint8_t ch = color >> 8;   uint8_t cl = color & 0xFF;

    // Оптимізація під FreeRTOS: розбиваємо цикл заповнення по рядках
    for (uint16_t i = 0; i < h; i++) {
        for (uint16_t j = 0; j < w; j++) {
            ILI9341_Software_SPI_Send(ch);
            ILI9341_Software_SPI_Send(cl);
        }

        // КВАНТУВАННЯ: Після кожного заповненого рядка фігури добровільно
        // поступаємося процесором для миттєвої обробки кадру мікрофона
        if (osKernelGetState() == osKernelRunning) {
            osThreadYield();
        }
    }
    GPIOD->BSRR = GPIO_PIN_0; // CS -> INACTIVE (PD0=1)
}

void ILI9341_FillScreen(uint16_t color) {
    ILI9341_FillRectangle(0, 0, ILI9341_Width, ILI9341_Height, color);
}

void ILI9341_DrawPixel(uint16_t x, uint16_t y, uint16_t color) {
    if ((x >= ILI9341_Width) || (y >= ILI9341_Height)) return;
    ILI9341_SetAddressWindow(x, y, x, y);

    GPIOD->BSRR = GPIO_PIN_3 | ((uint32_t)GPIO_PIN_0 << 16); // DC -> DATA, CS -> ACTIVE

    ILI9341_Software_SPI_Send(color >> 8);
    ILI9341_Software_SPI_Send(color & 0xFF);

    GPIOD->BSRR = GPIO_PIN_0; // CS -> INACTIVE
}

void ILI9341_DrawRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
    for (uint16_t i = x; i < x + w; i++) {
        ILI9341_DrawPixel(i, y, color);
        ILI9341_DrawPixel(i, y + h - 1, color);
    }
    for (uint16_t i = y; i < y + h; i++) {
        ILI9341_DrawPixel(x, i, color);
        ILI9341_DrawPixel(x + w - 1, i, color);
    }
}

void ILI9341_DrawChar(uint16_t x, uint16_t y, char ch, LCD_FontDef font, uint16_t color, uint16_t bgcolor) {
    if (ch < 0x20 || ch > 0x7E) return;

    uint32_t char_index = ch - 0x20;
    uint8_t bytes_per_line = (font.width + 7) / 8;
    uint32_t char_offset = char_index * font.height * bytes_per_line;

    ILI9341_SetAddressWindow(x, y, x + font.width - 1, y + font.height - 1);

    GPIOD->BSRR = GPIO_PIN_3 | ((uint32_t)GPIO_PIN_0 << 16); // DC -> DATA, CS -> ACTIVE

    for (uint8_t i = 0; i < font.height; i++) {
        for (uint8_t j = 0; j < font.width; j++) {
            uint8_t byte_shift = j / 8;
            uint8_t bit_mask = 0x80 >> (j % 8);

            uint8_t current_byte = font.data[char_offset + (i * bytes_per_line) + byte_shift];
            uint16_t current_color = (current_byte & bit_mask) ? color : bgcolor;

            ILI9341_Software_SPI_Send(current_color >> 8);
            ILI9341_Software_SPI_Send(current_color & 0xFF);
        }
    }
    GPIOD->BSRR = GPIO_PIN_0; // CS -> INACTIVE
}

void ILI9341_Fast_WriteString(uint16_t x, uint16_t y, const char *str, LCD_FontDef font, uint16_t color, uint16_t bgcolor) {
    uint16_t start_x = x;
    while (*str) {
        if (*str == '\n') { x = start_x; y += font.height; str++; continue; }
        if (*str == '\r') { x = start_x; str++; continue; }
        if (x + font.width > ILI9341_Width) { x = start_x; y += font.height; }
        if (y + font.height > ILI9341_Height) break;

        ILI9341_DrawChar(x, y, *str, font, color, bgcolor);
        x += font.width;
        str++;

        // КВАНТУВАННЯ: Після кожного виведеного символу перериваємось,
        // повністю звільняючи шину та ядро для 48 кГц аудіо-конвеєра
        if (osKernelGetState() == osKernelRunning) {
            osThreadYield();
        }
    }
}

void ILI9341_WriteString(uint16_t x, uint16_t y, const char *str, LCD_FontDef font, uint16_t color, uint16_t bgcolor) {
    ILI9341_Fast_WriteString(x, y, str, font, color, bgcolor);
}

void ILI9341_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color) {
    int16_t dx = abs(x1 - x0);  int16_t dy = abs(y1 - y0);
    int16_t sx = (x0 < x1) ? 1 : -1;  int16_t sy = (y0 < y1) ? 1 : -1;
    int16_t err = dx - dy;
    while (1) {
        ILI9341_DrawPixel(x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        int16_t e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx) { err += dx; y0 += sy; }
    }
}

void ILI9341_DrawTriangle(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color) {
    ILI9341_DrawLine(x0, y0, x1, y1, color);
    ILI9341_DrawLine(x1, y1, x2, y2, color);
    ILI9341_DrawLine(x2, y2, x0, y0, color);
}
