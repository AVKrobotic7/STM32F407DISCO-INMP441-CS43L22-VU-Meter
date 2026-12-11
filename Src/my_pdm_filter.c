//AVKrobotics 2026 06 05

//AVKrobotics
#include "my_pdm_filter.h"

// Фільтр високих частот (зрізає інфразвуковий рокіт і гул мікрофона)
static int16_t Filter_HPF_AntiRumble(int16_t sample) {
    static int32_t x1 = 0, y1 = 0;
    int32_t x0 = sample;

    int32_t y0 = x0 - x1 + ((y1 * 230) >> 8);

    x1 = x0;
    y1 = y0;
    return (int16_t)y0;
}

// ОНОВЛЕНО: Двокаскадний надлегкий ФНЧ (Low-Pass Filter) для повної ліквідації ВЧ-шипіння
static int16_t Filter_LPF_AntiHiss(int16_t sample) {
    static int32_t y1 = 0, y2 = 0;

    // Каскад 1: м'яке експоненційне згладжування
    int32_t y0_1 = ((sample * 64) + (y1 * 192)) >> 8;
    y1 = y0_1;

    // Каскад 2: додаткова фільтрація залишків «вітру» квантування
    int32_t y0_2 = ((y0_1 * 64) + (y2 * 192)) >> 8;
    y2 = y0_2;

    return (int16_t)y0_2;
}

void My_PDM_To_PCM(uint16_t *pPdmBuf, int16_t *pPcmBuf, uint32_t pdm_samples) {
    uint32_t pcm_idx = 0;
    uint32_t ones_accumulator = 0;
    uint32_t bit_count = 0;

    // Йдемо по всьому PDM буферу слово за словом (Ваш еталонний метод)
    for (uint32_t i = 0; i < pdm_samples; i++) {
        uint16_t pdm_word = pPdmBuf[i];
        
        // Розраховуємо кількість одиниць за алгоритмом Хеммінга
        while (pdm_word) {
            pdm_word &= (pdm_word - 1);
            ones_accumulator++;
        }
        bit_count += 16;

        // Коли накопичили 64 біти (Коефіцієнт децимування = 64)
        if (bit_count >= 64) {
            // ВИПРАВЛЕНО: Зменшено первинний множник з 1024 до 256 для ліквідації хрипу
            int32_t pcm_val = ((int32_t)ones_accumulator - 32) * 600;

            // 1. Спочатку відсікаємо низькочастотний рокіт
            pcm_val = Filter_HPF_AntiRumble((int16_t)pcm_val);

            // 2. Потім глушимо ВЧ-шипіння вітру за двокаскадною схемою
            pcm_val = Filter_LPF_AntiHiss((int16_t)pcm_val);

            // Обмежувач амплітуди (Limiter)
            if (pcm_val > 32767)  pcm_val = 32767;
            if (pcm_val < -32768) pcm_val = -32768;

            // Записуємо готовий моно-семпл
            pPcmBuf[pcm_idx++] = (int16_t)pcm_val;

            // Скидаємо лічильники
            ones_accumulator = 0;
            bit_count = 0;
        }
    }
}
