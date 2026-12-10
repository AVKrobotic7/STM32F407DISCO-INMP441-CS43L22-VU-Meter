//AVKrobotics 2026 06 16

// AVKrobotics 2026 - FINAL PCM SHORT SYNCHRO MONOLITH AUDIO ENGINE (INMP441 RESOLVED)
#include "audio_loopback.h"
#include "stm32f4xx_hal.h"
#include "main.h"
#include "display_task.h"
#include "i2s.h"
#include "i2c.h"
#include "melody.h"
#include "audio_interrupts.h"
#include <string.h>
#include <stdlib.h>

#include "FreeRTOS.h"
#include "task.h"
#include "cmsis_os2.h"

#define PDM_BUFF_SIZE        512
#define PCM_BUFF_SIZE        1024
#define CS43L22_I2C_ADDR     0x94

// Світлодіодні макроси порту GPIOD
#define LED_GREEN_ON()      HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_SET)
#define LED_GREEN_OFF()     HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, GPIO_PIN_RESET)
#define LED_ORANGE_ON()     HAL_GPIO_WritePin(GPIOD, GPIO_PIN_13, GPIO_PIN_SET)
#define LED_ORANGE_OFF()    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_13, GPIO_PIN_RESET)
#define LED_RED_ON()        HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_SET)
#define LED_RED_OFF()       HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_RESET)
#define LED_BLUE_ON()       HAL_GPIO_WritePin(GPIOD, GPIO_PIN_15, GPIO_PIN_SET)
#define LED_BLUE_OFF()      HAL_GPIO_WritePin(GPIOD, GPIO_PIN_15, GPIO_PIN_RESET)

#define LED_GREEN_TOGGLE()  HAL_GPIO_TogglePin(GPIOD, GPIO_PIN_12)

osThreadId_t DiagAudioTaskHandle = NULL;
extern osMessageQueueId_t displayQueueHandle;

static int16_t  PcmTxBuffer[PCM_BUFF_SIZE];
static uint16_t PdmRxBuffer[PDM_BUFF_SIZE];
static int16_t  MonoPcmBuffer[PCM_BUFF_SIZE / 4];

extern I2C_HandleTypeDef hi2c1;
extern I2S_HandleTypeDef hi2s2;
extern I2S_HandleTypeDef hi2s3;

static int16_t Apply_Bandpass_100_1000Hz(int16_t input_sample);
static void Local_Generate_Fast_Tone(int16_t *pDst, uint32_t note_index, uint32_t samples_count);
static void Process_And_Filter_Audio(int16_t *pSrc, int16_t *pDst, uint32_t samples_count);
static void Loopback_Local_Delay_ms(uint32_t ms);

static void Loopback_Local_Delay_ms(uint32_t ms) {
    volatile uint32_t count = ms * 35000;
    while (count--) { __asm volatile("nop"); }
}

/**
  * @brief  Ініціалізація кодека під PCM короткий синхрокадр
  */
void CS43L22_Local_Init(void) {
    uint8_t reg[2];
    LED_RED_ON();

    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_5, GPIO_PIN_SET);
    osDelay(15);
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_4, GPIO_PIN_RESET);
    osDelay(15);
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_4, GPIO_PIN_SET);
    osDelay(20);

    reg[0] = 0x02; reg[1] = 0x01; HAL_I2C_Master_Transmit(&hi2c1, CS43L22_I2C_ADDR, reg, 2, 5);
    reg[0] = 0x04; reg[1] = 0xAF; HAL_I2C_Master_Transmit(&hi2c1, CS43L22_I2C_ADDR, reg, 2, 5);

    // ЗМІНЕНО: Конфігуруємо кодек на прийом нативного PCM-Short стандарту (регістр 0x06)
    reg[0] = 0x06; reg[1] = 0x04; HAL_I2C_Master_Transmit(&hi2c1, CS43L22_I2C_ADDR, reg, 2, 5);

    reg[0] = 0x20; reg[1] = 0x00; HAL_I2C_Master_Transmit(&hi2c1, CS43L22_I2C_ADDR, reg, 2, 5);
    reg[0] = 0x21; reg[1] = 0x00; HAL_I2C_Master_Transmit(&hi2c1, CS43L22_I2C_ADDR, reg, 2, 5);
    reg[0] = 0x22; reg[1] = 0x00; HAL_I2C_Master_Transmit(&hi2c1, CS43L22_I2C_ADDR, reg, 2, 5);
    reg[0] = 0x02; reg[1] = 0x9E; HAL_I2C_Master_Transmit(&hi2c1, CS43L22_I2C_ADDR, reg, 2, 5);

    LED_RED_OFF();
}

/**
  * @brief  МОНОЛІТНА ЗАДAЧА: СТАРТОВІ НОТИ -> ЖИВИЙ PCM МІКРОФОН СТРИМ
  */
void vDiagAudioTask(void *argument) {
    static DisplayMsg_t local_player_msg;
    uint32_t ui_divider = 0;
    uint32_t samples_to_process = PCM_BUFF_SIZE / 4;

    osDelay(50);
    memset(PcmTxBuffer, 0, sizeof(PcmTxBuffer));
    CS43L22_Local_Init();

    // Стрім нот у PCM-форматі на кодек
    HAL_I2S_Transmit_DMA(&hi2s3, (uint16_t*)PcmTxBuffer, PCM_BUFF_SIZE);

    for (uint32_t i = 0; i < MELODY_LENGTH; i++) {
        local_player_msg.frequency = MyMelody[i].frequency;
        local_player_msg.duration = MyMelody[i].duration;
        local_player_msg.noteIndex = i;
        local_player_msg.volumeLevel = 60;

        if (displayQueueHandle != NULL) {
            osMessageQueuePut(displayQueueHandle, &local_player_msg, 0, 0);
        }

        uint32_t note_start = osKernelGetTickCount();
        while (osKernelGetTickCount() - note_start < MyMelody[i].duration) {
            Local_Generate_Fast_Tone(PcmTxBuffer, i, PCM_BUFF_SIZE);
            osDelay(10);
        }
    }

    // === КРОК Б: ПЕРЕХІД КОНТУРУ НА ЖИВИЙ PCM МІКРОФОН ===
    memset(PcmTxBuffer, 0, sizeof(PcmTxBuffer));
    LED_GREEN_OFF();
    LED_ORANGE_ON();

    extern DMA_HandleTypeDef hdma_spi2_rx;
    hi2s2.hdmarx = &hdma_spi2_rx;
    hdma_spi2_rx.Parent = &hi2s2;

    // Пуск нативного 16-бітного PCM-Short буфера прийому з лінії PC3
    HAL_I2S_Receive_DMA(&hi2s2, (uint16_t*)PdmRxBuffer, PDM_BUFF_SIZE);

    for(int k = 0; k < 2; k++) {
        LED_GREEN_ON();  osDelay(100);
        LED_GREEN_OFF(); osDelay(100);
    }
    LED_GREEN_ON();

    while(1) {
        LED_RED_ON();
        uint32_t flags = osThreadFlagsWait(0x01 | 0x02, osFlagsWaitAny, pdMS_TO_TICKS(200));
        LED_RED_OFF();

        if (flags == (uint32_t)osErrorTimeout) {
            continue;
        }

        LED_BLUE_ON();

        if (flags & 0x01) { // AUDIO_FLAG_MIC_HALF
            // У режимі PCM Short дані йдуть щільно без нульових слотів!
            // Робимо чисте покрокове копіювання семплів з вирівнюванням
            for (uint32_t i = 0; i < samples_to_process; i++) {
                MonoPcmBuffer[i] = (int16_t)PdmRxBuffer[i];
            }
            Process_And_Filter_Audio(MonoPcmBuffer, PcmTxBuffer, samples_to_process);
        }
        else if (flags & 0x02) { // AUDIO_FLAG_MIC_FULL
            uint32_t half_offset = PDM_BUFF_SIZE / 2;
            for (uint32_t i = 0; i < samples_to_process; i++) {
                MonoPcmBuffer[i] = (int16_t)PdmRxBuffer[half_offset + i];
            }
            Process_And_Filter_Audio(MonoPcmBuffer, &PcmTxBuffer[PCM_BUFF_SIZE / 2], samples_to_process);
        }

        LED_BLUE_OFF();

        // ОНОВЛЕННЯ VU-МЕТРА НА ЕКРАНІ
        ui_divider++;
        if (ui_divider >= 6) {
            ui_divider = 0;

            int16_t peak_value = 0;
            for (uint32_t i = 0; i < samples_to_process; i++) {
                int16_t sample = MonoPcmBuffer[i];
                if (sample < 0) sample = -sample;
                if (sample > peak_value) peak_value = sample;
            }

            // ====================================================================
            // ОПТИМІЗОВАНЕ ОНОВЛЕННЯ ДИСПЛЕЯ ТА МАСШТАБУ ШКАЛИ VU-МЕТРА
            // ====================================================================
                        // ЗМІНЕНО ДІЛЬНИК: Збільшено з 20 до 85!
                        // Це повністю заспокоює шкалу індикатора, прибирає хаотичні
                        // сплески в тиші, і змушує смужку реагувати строго на ваш реальний голос!
                        uint32_t bar_volume = (uint32_t)peak_value / 85;
                        if (bar_volume > 100) bar_volume = 100;

                        if (displayQueueHandle != NULL) {
                            local_player_msg.noteIndex = 999;
                            local_player_msg.frequency = 48000.0f;
                            local_player_msg.duration = 0;
                            local_player_msg.volumeLevel = (uint16_t)bar_volume;

                            osMessageQueuePut(displayQueueHandle, &local_player_msg, 0, 0);
                        }

                        LED_GREEN_TOGGLE();

        }
    }
}

static void Local_Generate_Fast_Tone(int16_t *pDst, uint32_t note_index, uint32_t samples_count) {
    static uint32_t sample_index = 0;
    const uint32_t note_half_periods[] = {91, 81, 72, 68, 61, 54, 48};
    uint32_t half_period = note_half_periods[note_index % 7];
    uint32_t dstIdx = 0;

    for (uint32_t i = 0; i < samples_count / 2; i++) {
        sample_index++;
        int16_t signal_sample = ((sample_index / half_period) % 2) ? 6000 : -6000;
        pDst[dstIdx++] = signal_sample; // Лівий канал
        pDst[dstIdx++] = signal_sample; // Правий канал
    }
}

static int16_t Apply_Bandpass_100_1000Hz(int16_t input_sample) {
    static int32_t x1 = 0, x2 = 0, y1 = 0, y2 = 0;
    int32_t x0 = input_sample;

    // БІХ-фільтр другого порядку зрізає високочастотний писк мікрофона
    int32_t y0 = (x0 - x2) + (1900 * y1 - 920 * y2) / 1000;
    x2 = x1; x1 = x0;
    y2 = y1; y1 = y0;
    if (y0 > 32767)  y0 = 32767;
    if (y0 < -32768) y0 = -32768;
    return (int16_t)y0;
}

/**
  * @brief  М'який цифровий ФНЧ (Low-Pass Filter) 1-го порядку
  *         Зрізає високочастотний тепловий шум мікрофона, прибираючи "вітер"
  */
static int16_t Apply_LowPass_1stOrder(int16_t input_sample) {
    static int32_t y1 = 0; // Стан попереднього відліку виходу
    int32_t x0 = input_sample;

    // Формула: y[n] = alpha * x[n] + (1 - alpha) * y[n-1]
    // Використовуємо цілочисельний коефіцієнт згладжування alpha = 0.25 (250 / 1000)
    // Це забезпечує ідеальну смугу пропускання для голосу, повністю гасячи ВЧ-гул.
    int32_t y0 = (250 * x0 + 750 * y1) / 1000;

    y1 = y0; // Зберігаємо поточний стан

    if (y0 > 32767)  y0 = 32767;
    if (y0 < -32768) y0 = -32768;
    return (int16_t)y0;
}

static void Process_And_Filter_Audio(int16_t *pSrc, int16_t *pDst, uint32_t samples_count) {
    uint32_t dstIdx = 0;
    for (uint32_t i = 0; i < samples_count; i++) {
        // Пропускаємо сигнал через новий стійкий фільтр 1-го порядку
        int16_t filtered = Apply_LowPass_1stOrder(pSrc[i]);

        // Передаємо чистий, м'який звук 1:1 без спотворень та переповнень!
        int32_t sample = filtered;

        pDst[dstIdx++] = (int16_t)sample; // Лівий канал ЦАП
        pDst[dstIdx++] = (int16_t)sample; // Правий канал ЦАП
    }
}



void AudioTask_Register(void) {
    const osThreadAttr_t diagTask_attributes = {
        .name = "MonolithAudioTask",
        .stack_size = 4096,
        .priority = (osPriority_t) osPriorityHigh,
    };
    DiagAudioTaskHandle = osThreadNew(vDiagAudioTask, NULL, &diagTask_attributes);
}
