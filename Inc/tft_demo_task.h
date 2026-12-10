// AVKrobotics 2026 06 13 - DEMO GRAPHICS HEADER
#ifndef __TFT_DEMO_TASK_H
#define __TFT_DEMO_TASK_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include "fonts.h" // Підтягуємо оригінальну структуру LCD_FontDef та її uint8_t поля

/* Прототипи функцій */
void ILI9341_App_DrawStar(int16_t cx, int16_t cy, int16_t r_out, int16_t r_in, uint8_t rays, uint16_t color);

/* Головний прототип циклу анімації із точними оригінальними типами */
void ILI9341_App_Demo_Loop(LCD_FontDef font_small, LCD_FontDef font_big);
void ILI9341_SetAddressWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);

#ifdef __cplusplus
}
#endif

#endif /* __TFT_DEMO_TASK_H */
