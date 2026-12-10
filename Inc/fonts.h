#ifndef __FONT_H
#define __FONT_H

#include <stdint.h>

// Структура для опису параметрів шрифту
typedef struct {
    const uint8_t *data; // Вказівник на таблицю бітмапу
    uint8_t width;       // Ширина символу в пікселях
    uint8_t height;      // Висота символу в пікселях
} LCD_FontDef;

// Оголошення шрифтів для зовнішнього використання
extern const LCD_FontDef Font_8x12;
extern const LCD_FontDef Font_5x8;

#endif /* __FONT_H */
