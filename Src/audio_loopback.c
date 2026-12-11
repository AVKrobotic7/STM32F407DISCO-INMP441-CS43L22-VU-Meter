//AVKrobotics 2026 06 16

//AVKrobotics 2026 06 16

// AVKrobotics 2026 - FINAL I2S PHILIPS 24B->16B SYNCHRO MONOLITH AUDIO ENGINE (INMP441 RESOLVED)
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

/* Для I2S_DATAFORMAT_24B HAL умножает Size на 2: 512 слов = 1024 полуслова (uint16_t) */
#define PDM_DMA_SAMPLES      512
#define PDM_BUFF_SIZE        1024
#define PCM_BUFF_SIZE        512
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
static int16_t  MonoPcmBuffer[128];

extern I2C_HandleTypeDef hi2c1;
extern I2S_HandleTypeDef hi2s2;
extern I2S_HandleTypeDef hi2s3;

static int16_t Apply_LowPass_1stOrder(int16_t input_sample);
static void Local_Generate_Fast_Tone(int16_t *pDst, uint32_t note_index, uint32_t samples_count);
static void Process_And_Filter_Audio(int16_t *pSrc, int16_t *pDst, uint32_t samples_count);

/**
  * @brief  Ініціалізація кодека під стандарт I2S Philips 16-bit
  */
void CS43L22_Local_Init(void) {
    uint8_t reg[2];

    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_5, GPIO_PIN_SET);
    osDelay(15);
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_4, GPIO_PIN_RESET);
    osDelay(15);
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_4, GPIO_PIN_SET);
    osDelay(20);

    reg[0] = 0x02; reg[1] = 0x01; HAL_I2C_Master_Transmit(&hi2c1, CS43L22_I2C_ADDR, reg, 2, 5);
    reg[0] = 0x04; reg[1] = 0xAF; HAL_I2C_Master_Transmit(&hi2c1, CS43L22_I2C_ADDR, reg, 2, 5);

    /* Стандарт I2S Philips, 16-bit (биты DIF[1:0] = 01, AWLEN[1:0] = 11 -> 0x07) */
    reg[0] = 0x06; reg[1] = 0x07; HAL_I2C_Master_Transmit(&hi2c1, CS43L22_I2C_ADDR, reg, 2, 5);

    reg[0] = 0x20; reg[1] = 0x00; HAL_I2C_Master_Transmit(&hi2c1, CS43L22_I2C_ADDR, reg, 2, 5);
    reg[0] = 0x21; reg[1] = 0x00; HAL_I2C_Master_Transmit(&hi2c1, CS43L22_I2C_ADDR, reg, 2, 5);
    reg[0] = 0x22; reg[1] = 0x00; HAL_I2C_Master_Transmit(&hi2c1, CS43L22_I2C_ADDR, reg, 2, 5);
    reg[0] = 0x02; reg[1] = 0x9E; HAL_I2C_Master_Transmit(&hi2c1, CS43L22_I2C_ADDR, reg, 2, 5);
}

/**
  * @brief  МОНОЛІТНА ЗАДАЧА: СТАРТОВІ НОТИ -> ЖИВИЙ I2S МІКРОФОН СТРИМ
  */
void vDiagAudioTask(void *argument) {
    static DisplayMsg_t local_player_msg;
    uint32_t ui_divider = 0;
    const uint32_t mono_samples = 128; /* 512 полуслов в половине RX буфера / 4 полуслова на стерео-кадр 24B */

    osDelay(50);
    memset(PcmTxBuffer, 0, sizeof(PcmTxBuffer));
    memset(PdmRxBuffer, 0, sizeof(PdmRxBuffer));
    CS43L22_Local_Init();

    /* Стрім стартових нот у 16-бітному I2S Philips на кодек */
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

    /* === КРОК Б: ПЕРЕХІД КОНТУРУ НА ЖИВИЙ МІКРОФОН INMP441 === */
    memset(PcmTxBuffer, 0, sizeof(PcmTxBuffer));
    memset(PdmRxBuffer, 0, sizeof(PdmRxBuffer));

    extern DMA_HandleTypeDef hdma_spi2_rx;
    hi2s2.hdmarx = &hdma_spi2_rx;
    hdma_spi2_rx.Parent = &hi2s2;

    /* Передаємо PDM_DMA_SAMPLES = 512 (HAL помножить на 2 для 24B -> 1024 uint16_t, рівно розмір PdmRxBuffer!) */
    if (HAL_I2S_Receive_DMA(&hi2s2, (uint16_t*)PdmRxBuffer, PDM_DMA_SAMPLES) != HAL_OK) {
        while(1) {
            LED_RED_ON(); osDelay(150);
            LED_RED_OFF(); osDelay(150);
        }
    }

    while(1) {
        uint32_t flags = osThreadFlagsWait(0x01 | 0x02, osFlagsWaitAny, pdMS_TO_TICKS(200));

        if (flags == (uint32_t)osErrorTimeout) {
            continue;
        }

        if (flags & 0x01) { // AUDIO_FLAG_MIC_HALF (перші 512 полуслів = 128 стерео-кадрів 24B)
            for (uint32_t i = 0; i < mono_samples; i++) {
                /* Старші 16 біт лівого каналу INMP441 (якщо L/R підключено до 3.3V — замініть на [i * 4 + 2]) */
                MonoPcmBuffer[i] = (int16_t)PdmRxBuffer[i * 4];
            }
            /* 128 моно-семплів -> 256 стерео-полуслів у першу половину PcmTxBuffer */
            Process_And_Filter_Audio(MonoPcmBuffer, PcmTxBuffer, mono_samples);
        }
        else if (flags & 0x02) { // AUDIO_FLAG_MIC_FULL (другі 512 полуслів = 128 стерео-кадрів 24B)
            uint32_t half_offset = PDM_BUFF_SIZE / 2;
            for (uint32_t i = 0; i < mono_samples; i++) {
                MonoPcmBuffer[i] = (int16_t)PdmRxBuffer[half_offset + i * 4];
            }
            /* 128 моно-семплів -> 256 стерео-полуслів у другу половину PcmTxBuffer */
            Process_And_Filter_Audio(MonoPcmBuffer, &PcmTxBuffer[PCM_BUFF_SIZE / 2], mono_samples);
        }

        /* ОНОВЛЕННЯ VU-МЕТРА НА ЕКРАНІ */
        ui_divider++;
        if (ui_divider >= 8) {
            ui_divider = 0;

            int16_t peak_value = 0;
            for (uint32_t i = 0; i < mono_samples; i++) {
                int16_t sample = MonoPcmBuffer[i];
                if (sample < 0) sample = -sample;
                if (sample > peak_value) peak_value = sample;
            }

            uint32_t bar_volume = (uint32_t)peak_value / 85;
            if (bar_volume > 100) bar_volume = 100;

            if (displayQueueHandle != NULL) {
                local_player_msg.noteIndex = 999;
                local_player_msg.frequency = 48000.0f;
                local_player_msg.duration = 0;
                local_player_msg.volumeLevel = (uint16_t)bar_volume;

                osMessageQueuePut(displayQueueHandle, &local_player_msg, 0, 0);
            }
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
        pDst[dstIdx++] = signal_sample;
        pDst[dstIdx++] = signal_sample;
    }
}

static int16_t Apply_LowPass_1stOrder(int16_t input_sample) {
    static int32_t y1 = 0;
    int32_t x0 = input_sample;

    int32_t y0 = (250 * x0 + 750 * y1) / 1000;
    y1 = y0;

    if (y0 > 32767)  y0 = 32767;
    if (y0 < -32768) y0 = -32768;
    return (int16_t)y0;
}

static void Process_And_Filter_Audio(int16_t *pSrc, int16_t *pDst, uint32_t samples_count) {
    uint32_t dstIdx = 0;
    for (uint32_t i = 0; i < samples_count; i++) {
        int16_t filtered = Apply_LowPass_1stOrder(pSrc[i]);
        pDst[dstIdx++] = filtered;
        pDst[dstIdx++] = filtered;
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
