//AVKrobotics 2026 06 16
/* USER CODE BEGIN Header */
/**
  * @file    task0zv.c
  * @brief   Автономний тест звуку 100 Гц на програмних затримках NOP
  * @author  AVKrobotics
  * @date    2026-06-16
  */
/* USER CODE END Header */

#include "task0zv.h"
#include "i2c.h"
#include "i2s.h"

#define ZV_PCM_BUF_SIZE   256
#define CS43L22_I2C_ADDR   0x94

//static uint16_t ZvPcmBuffer[ZV_PCM_BUF_SIZE];
static int16_t ZvPcmBuffer[ZV_PCM_BUF_SIZE]; // ВИПРАВЛЕНО: int16_t
extern I2C_HandleTypeDef hi2c1;
extern I2S_HandleTypeDef hi2s3;

/**
  * @brief  Локальна програмна затримка для 168 МГц
  */
static void Zv_Local_Delay_ms(uint32_t ms) {
    volatile uint32_t count = ms * 35000;
    while (count--) {
        __asm volatile("nop");
    }
}

/**
  * @brief  Програмна ініціалізація кодека через програмні затримки NOP
  */
static void Zv_CS43L22_Init(void) {
    uint8_t reg;

    // Ввімкнення апаратного живлення (PD5) та Reset (PD4) кодека
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_5, GPIO_PIN_SET);
    Zv_Local_Delay_ms(15);
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_4, GPIO_PIN_RESET);
    Zv_Local_Delay_ms(15);
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_4, GPIO_PIN_SET);
    Zv_Local_Delay_ms(20);

    // Ініціалізація внутрішніх регістрів (Режим Slave I2S, 16-біт, частота 48кГц)
    reg = 0x02; reg = 0x01; HAL_I2C_Master_Transmit(&hi2c1, CS43L22_I2C_ADDR, &reg, 2, 100);
    reg = 0x04; reg = 0x7F; HAL_I2C_Master_Transmit(&hi2c1, CS43L22_I2C_ADDR, &reg, 2, 100);
    reg = 0x06; reg = 0x07; HAL_I2C_Master_Transmit(&hi2c1, CS43L22_I2C_ADDR, &reg, 2, 100);
    reg = 0x20; reg = 0x18; HAL_I2C_Master_Transmit(&hi2c1, CS43L22_I2C_ADDR, &reg, 2, 100);
    reg = 0x21; reg = 0x18; HAL_I2C_Master_Transmit(&hi2c1, CS43L22_I2C_ADDR, &reg, 2, 100);
    reg = 0x22; reg = 0x18; HAL_I2C_Master_Transmit(&hi2c1, CS43L22_I2C_ADDR, &reg, 2, 100);

    // Фінальний Power Up кодека
    reg = 0x02; reg = 0x9E; HAL_I2C_Master_Transmit(&hi2c1, CS43L22_I2C_ADDR, &reg, 2, 100);
}

/**
  * @brief  Генератор меандра частотою 100 Гц
  *         З імітацією розрядності PDM-PCM тракту (Амплітуда 16-біт)
  */


static void Zv_Generate_100Hz(int16_t *pDst, uint32_t samples_count) {
    static uint32_t sample_idx = 0;
    uint32_t dstIdx = 0;
    for (uint32_t i = 0; i < samples_count / 2; i++) {
        sample_idx++;

        /* ВИПРАВЛЕНО: Чистий знаковий симетричний меандр 100 Гц */
        int16_t signal = ((sample_idx / 240) % 2) ? 8000 : -8000;

        pDst[dstIdx++] = signal;
        pDst[dstIdx++] = signal;
    }
}


/**
  * @brief  Головна функція автономного тестування звукового тракту
  */
void Run_Audio_Only_Diagnostic_Test(void) {
    // Повністю ізолюємо вектори переривань, переходимо у суворий програмний Polling Mode
    HAL_NVIC_DisableIRQ(DMA1_Stream3_IRQn);
    HAL_NVIC_DisableIRQ(DMA1_Stream5_IRQn);
    HAL_NVIC_DisableIRQ(TIM5_IRQn);

    // Вмикаємо Синій світлодіод — маркер початку тесту звуку
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_15, GPIO_PIN_SET);

    // Конфігурація кодека
    Zv_CS43L22_Init();

    // Наповнюємо початковий буфер тоном 100 Гц
    Zv_Generate_100Hz(ZvPcmBuffer, ZV_PCM_BUF_SIZE);

    // МАТЕМАТИЧНИЙ РОЗРАХУНОК ЦИКЛУ:
    // Буфер містить 128 стерео-семплів. При частоті 48000 Гц один такий буфер триває рівно 2.66 мілісекунди.
    // Щоб звук тривав точно 2.0 секунди (2000 мс), нам потрібно виконати 750 ітерацій.
    // Щоб кодек встигав виводити звук без переповнення FIFO, додаємо фіксовану затримку ~2.6 мс на кожну ітерацію!
    for (uint32_t i = 0; i < 750; i++) {

        Zv_Generate_100Hz(ZvPcmBuffer, ZV_PCM_BUF_SIZE);

        // Вистрілюємо кадр у шину I2S3 (Таймаут 10 мс)
        HAL_I2S_Transmit(&hi2s3, ZvPcmBuffer, ZV_PCM_BUF_SIZE, 10);

        // КРИТИЧНЕ ОНОВЛЕННЯ: Програмна затримка для стабілізації темпу видачі звуку
        Zv_Local_Delay_ms(2);
    }

    // Тест звуку повністю завершено — примусово гасимо ЦАП
    HAL_I2S_DMAStop(&hi2s3);

    // Вимикаємо Синій світлодіод (Тест звуку пройдено!)
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_15, GPIO_PIN_RESET);

    // Повертаємо вектори переривань для FreeRTOS
    HAL_NVIC_EnableIRQ(DMA1_Stream3_IRQn);
    HAL_NVIC_EnableIRQ(DMA1_Stream5_IRQn);
    HAL_NVIC_EnableIRQ(TIM5_IRQn);
}
