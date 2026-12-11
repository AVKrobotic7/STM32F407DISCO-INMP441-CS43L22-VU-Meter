//AVKrobotics 2026 06 16
#ifndef __ILI9341_H
#define __ILI9341_H

#include "stm32f4xx_hal.h"
#include "fonts.h"

// Фізичні розміри матриці дисплея за замовчуванням
#define ILI9341_WIDTH  240
#define ILI9341_HEIGHT 320

// Базова палітра кольорів (Формат RGB565)
#define ILI9341_BLACK   0x0000
#define ILI9341_BLUE    0x001F
#define ILI9341_RED     0xF800
#define ILI9341_GREEN   0x07E0
#define ILI9341_CYAN    0x07FF
#define ILI9341_MAGENTA 0xF811
#define ILI9341_YELLOW  0xF930
#define ILI9341_WHITE   0xFFFF

// ВИПРАВЛЕНО: Апаратний SPI1 повністю вимкнено для усунення колізій із звуком I2S!
// Усі згадки про hspi1 та дескриптори апаратної шини видалено.

// ==============================================================================
// ПОВНА СИНХРОНІЗАЦІЯ З MAIN.H ЧЕРЕЗ НАТИВНІ МАКРОСИ CUBEMX (ПОРТ E)
// ==============================================================================
#define ILI9341_SCK_LINE(state)   HAL_GPIO_WritePin(SOFT_SPI_SCK_GPIO_Port, SOFT_SPI_SCK_Pin, state)
#define ILI9341_MOSI_LINE(state)  HAL_GPIO_WritePin(SOFT_SPI_MOSI_GPIO_Port, SOFT_SPI_MOSI_Pin, state)

// Синхронізація ліній керування дисплея (Порт D)
#define ILI9341_CS_LINE(state)    HAL_GPIO_WritePin(ILI9341_CS_GPIO_Port, ILI9341_CS_Pin, state)
#define ILI9341_RST_LINE(state)   HAL_GPIO_WritePin(ILI9341_RST_GPIO_Port, ILI9341_RST_Pin, state)
#define ILI9341_DC_LINE(state)    HAL_GPIO_WritePin(ILI9341_DC_GPIO_Port, ILI9341_DC_Pin, state)

// Локальне мапування портів для внутрішніх функцій драйвера ili9341.c
#define ILI9341_CS_PORT           ILI9341_CS_GPIO_Port
#define ILI9341_CS_PIN            ILI9341_CS_Pin
#define ILI9341_RST_PORT          ILI9341_RST_GPIO_Port
#define ILI9341_RST_PIN           ILI9341_RST_Pin
#define ILI9341_DC_PORT           ILI9341_DC_GPIO_Port
#define ILI9341_DC_PIN            ILI9341_DC_Pin
// ==============================================================================


// Глобальні змінні геометрії (визначені в ili9341.c)
extern uint16_t ILI9341_Width;
extern uint16_t ILI9341_Height;

// Прототипи функцій драйвера
void ILI9341_Init(void);
void ILI9341_SetRotation(uint8_t rotation);
// УЗГОДЖЕНО: Функція адресації вікна
void ILI9341_SetAddressWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
void ILI9341_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
void ILI9341_FillScreen(uint16_t color);
void ILI9341_DrawChar(uint16_t x, uint16_t y, char ch, LCD_FontDef font, uint16_t color, uint16_t bgcolor);
void ILI9341_WriteString(uint16_t x, uint16_t y, const char* str, LCD_FontDef font, uint16_t color, uint16_t bgcolor);
void ILI9341_DrawRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void ILI9341_FillRectangle(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);

// Додаткові геометричні примітиви
void ILI9341_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color);
void ILI9341_DrawTriangle(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);
void ILI9341_DrawCircle(uint16_t x0, uint16_t y0, uint16_t r, uint16_t color);
void ILI9341_DrawFilledCircle(uint16_t x0, uint16_t y0, uint16_t r, uint16_t color);

// Прототипи функцій прискореного горизонтального рушія
void ILI9341_Fast_Horizontal_DrawChar(uint16_t x, uint16_t y, char ch, LCD_FontDef font, uint16_t color, uint16_t bgcolor);
void ILI9341_Fast_WriteString(uint16_t x, uint16_t y, const char *str, LCD_FontDef font, uint16_t color, uint16_t bgcolor);

#endif /* __ILI9341_H */
