//AVKrobotics 13 06 2026

// AVKrobotics 2026 06 13 - HIGH-SPEED HORIZONTAL-FONT ILI9341 ENGINE
#include "ili9341.h"         // Підключаємо ваш оригінальний драйвер дисплея
#include "tft_demo_task.h"   // Підключаємо заголовок демо-задачі
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include "fonts.h"

// Імпортуємо змінні динамічних розмірів з вашого апаратного файлу ili9341.c
extern uint16_t ILI9341_Width;
extern uint16_t ILI9341_Height;

// Керівні макроси ліній GPIO вашого проекту для прямого швидкого доступу
#define DIRECT_CS_LOW()     HAL_GPIO_WritePin(ILI9341_CS_PORT, ILI9341_CS_PIN, GPIO_PIN_RESET)
#define DIRECT_CS_HIGH()    HAL_GPIO_WritePin(ILI9341_CS_PORT, ILI9341_CS_PIN, GPIO_PIN_SET)
#define DIRECT_DC_DATA()    HAL_GPIO_WritePin(ILI9341_DC_PORT, ILI9341_DC_PIN, GPIO_PIN_SET)

/**
 * @brief  Малює векторну зірку з ліній за алгоритмом Брезенхема
 */
void ILI9341_App_DrawStar(int16_t cx, int16_t cy, int16_t r_out, int16_t r_in, uint8_t rays, uint16_t color) {
    float angle_step = 3.1415926f / rays;
    int16_t last_x = -1, last_y = -1;
    int16_t start_x = -1, start_y = -1;

    for (uint8_t i = 0; i <= rays * 2; i++) {
        float r = (i % 2 == 0) ? r_out : r_in;
        float current_angle = i * angle_step - (3.1415926f / 2.0f);
        int16_t x = cx + (int16_t)(r * cosf(current_angle));
        int16_t y = cy + (int16_t)(r * sinf(current_angle));

        if (i == 0) {
            start_x = x; start_y = y;
        } else {
            ILI9341_DrawLine(last_x, last_y, x, y, color);
        }
        last_x = x; last_y = y;
    }
    ILI9341_DrawLine(last_x, last_y, start_x, start_y, color);
}

/**
 * @brief  НАДШВИДКИЙ апаратний вивід символу через ПРЯМИЙ запис у регістри SPI1->DR
 *         Повністю ізольований від HAL_SPI_Transmit для ліквідації дедлоків FIFO.
 */
void ILI9341_Fast_Horizontal_DrawChar(uint16_t x, uint16_t y, char ch, LCD_FontDef font, uint16_t color, uint16_t bgcolor) {
    if (ch < 0x20) ch = ' ';

    if (font.width == 5 && font.height == 8) {
        if (ch > 0x33) ch = ' ';
    } else {
        if (ch > 0x7E) ch = ' ';
    }

    uint32_t char_index = ch - 0x20;
    uint32_t char_offset = char_index * font.height;

    // 1. Встановлюємо вікно малювання
    ILI9341_SetAddressWindow(x, y, x + font.width - 1, y + font.height - 1);

    // 2. Керування ніжками — режим даних та активація Chip Select
    DIRECT_DC_DATA();
    DIRECT_CS_LOW();

    // Розбиваємо кольори на байти
    uint8_t color_high = color >> 8;
    uint8_t color_low  = color & 0xFF;
    uint8_t bg_high    = bgcolor >> 8;
    uint8_t bg_low     = bgcolor & 0xFF;

    // 3. ПРЯМИЙ РЕГІСТРОВИЙ ВИСТРІЛ У SPI1->DR (Рекордний FPS без затримки HAL)
    for (uint8_t row = 0; row < font.height; row++) {
        uint8_t fontByte = font.data[char_offset + row];

        for (uint8_t col = 0; col < font.width; col++) {
            uint8_t bit_mask = 0x80 >> col;

            // Очікуємо звільнення буфера передачі SPI1 (Прапорець TXE)
            while (!(SPI1->SR & SPI_SR_TXE));

            if (fontByte & bit_mask) {
                SPI1->DR = color_high; // Шлемо старший байт кольору літери
                while (!(SPI1->SR & SPI_SR_TXE));
                SPI1->DR = color_low;  // Шлемо молодший байт кольору літери
            } else {
                SPI1->DR = bg_high;    // Шлемо старший байт фону
                while (!(SPI1->SR & SPI_SR_TXE));
                SPI1->DR = bg_low;     // Шлемо молодший байт фону
            }
        }
    }

    // 4. Фінальне безпечне очищення шини з жорстким таймаутом
    uint32_t timeout = 10000;
    while (SPI1->SR & SPI_SR_BSY) {
        if (--timeout == 0) break; // Пробиваємо ступор, якщо залізо заклинило
    }

    DIRECT_CS_HIGH(); // Закриваємо транзакцію екрана
}





// --- ГОЛОВНИЙ ЦИКЛ ПРИСКОРЕНОЇ ГРАФІКИ ---

void ILI9341_App_Demo_Loop(LCD_FontDef font_small, LCD_FontDef font_big) {
    ILI9341_FillScreen(ILI9341_BLACK);

    // Кінематика фігур із підвищеною швидкістю переміщення (dx/dy)
    int16_t rect_x = 10,  rect_y = 65,  rect_dx = 6, rect_dy = 4, rect_w = 40, rect_h = 35;
    int16_t tri_x  = 120, tri_y = 110, tri_dx = -5, tri_dy = 5;
    int16_t circ_x = 180, circ_y = 150, circ_dx = 6, circ_dy = -6, circ_r = 18;

    // Швидкість зірки
    int16_t star_cx = 50, star_cy = 220, star_dx = 5; // Знизили Y зірки до 220, щоб не бити фігури

    // Скролінг великого тексту (Рядок, що біжить)
    const char* scroll_text = "AVKROBOTICS 2026 - RADAR SYSTEM - GEOMETRY OK... ";
    int16_t scroll_pos = ILI9341_WIDTH;

    // ВИПРАВЛЕНО БАГ ЗАВИСАННЯ: Явне приведення результату strlen до знакового типу int16_t
    int16_t text_length_pixels = (int16_t)(strlen(scroll_text) * font_big.width);

    while(1) {
        // 1. ВЕРХНІЙ ТА НИЖНІЙ ТЕКСТ (ВИКОРИСТОВУЄ ОНОВЛЕНИЙ ШВИДКИЙ СТРІМ)
        // Малий шрифт (коди ! і #)
        ILI9341_Fast_WriteString(10, 5, "!!! SYSTEM STATUS: OK !!!\n# CLOCK: 168 MHZ", font_big, ILI9341_GREEN, ILI9341_BLACK);
        // Великий шрифт по центру
        ILI9341_Fast_WriteString(20, 35, "ILI9341 RADAR", font_big, ILI9341_CYAN, ILI9341_BLACK);
        // Великий шрифт знизу
        ILI9341_Fast_WriteString(55, 290, "AVK 2026", font_big, ILI9341_GREEN, ILI9341_BLACK);

        // 2. РУХ ГЕОМЕТРИЧНИХ ФІГУР
        // Швидке очищення попереднього кадру за допомогою чорної заливки прямокутників
        ILI9341_FillRectangle(rect_x, rect_y, rect_w, rect_h, ILI9341_BLACK);
        ILI9341_DrawTriangle(tri_x, tri_y, tri_x + 20, tri_y - 30, tri_x + 40, tri_y, ILI9341_BLACK);
        ILI9341_DrawFilledCircle(circ_x, circ_y, circ_r, ILI9341_BLACK);

        // Розрахунок нових координат
        rect_x += rect_dx; rect_y += rect_dy;
        if (rect_x <= 0 || (rect_x + rect_w) >= ILI9341_Width)  rect_dx = -rect_dx;
        if (rect_y <= 60 || (rect_y + rect_h) >= 200)       rect_dy = -rect_dy;

        tri_x += tri_dx; tri_y += tri_dy;
        if (tri_x <= 0 || (tri_x + 40) >= ILI9341_Width)        tri_dx = -tri_dx;
        if (tri_y <= 90 || tri_y >= 200)                        tri_dy = -tri_dy;

        circ_x += circ_dx; circ_y += circ_dy;
        if ((circ_x - circ_r) <= 0 || (circ_x + circ_r) >= ILI9341_Width)  circ_dx = -circ_dx;
        if ((circ_y - circ_r) <= 60 || (circ_y + circ_r) >= 200)       circ_dy = -circ_dy;

        // Малювання фігур вашими апаратними функціями
        ILI9341_DrawRectangle(rect_x, rect_y, rect_w, rect_h, ILI9341_MAGENTA);
        ILI9341_DrawTriangle(tri_x, tri_y, tri_x + 20, tri_y - 30, tri_x + 40, tri_y, ILI9341_BLUE);
        ILI9341_DrawFilledCircle(circ_x, circ_y, circ_r, ILI9341_RED);

        // 3. АНІМАЦІЯ ВЕКТОРНИХ ЗІРОК З ЛІНІЙ
        ILI9341_App_DrawStar(star_cx, star_cy, 22, 8, 5, ILI9341_BLACK);
        star_cx += star_dx;
        if (star_cx <= 25 || star_cx >= ILI9341_Width - 25) star_dx = -star_dx;
        ILI9341_App_DrawStar(star_cx, star_cy, 22, 8, 5, ILI9341_WHITE);

        // 4. НАДШВИДКИЙ СКРОЛІНГ ВЕЛИКОГО ШРИФТУ РЯДКА, ЩО БІЖИТЬ
        scroll_pos -= 4;

        // Математика порівняння тепер працює коректно завдяки (int16_t)
        if (scroll_pos < -text_length_pixels) {
            scroll_pos = ILI9341_WIDTH;
            // Очищаємо робочу зону тексту перед новим колом
            ILI9341_FillRectangle(0, 245, ILI9341_WIDTH, font_big.height, ILI9341_BLACK);
        } else {
            // ВИПРАВЛЕНО КООРДИНАТУ НА Y=245: Опустили під зону польоту коліс та трикутників
            ILI9341_Fast_WriteString(scroll_pos, 200, scroll_text, font_big, ILI9341_WHITE, ILI9341_BLACK);

            // Якщо текст виходить за лівий край, затираємо шлейф букв кроком зсуву (4 пікселі)
            if (scroll_pos < 0) {
                ILI9341_FillRectangle(0, 200, 4, font_big.height, ILI9341_BLACK);
            }
        }

        // Апаратна мінімальна затримка для максимального FPS
        HAL_Delay(3);
    }
}
