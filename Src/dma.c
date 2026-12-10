//AVKrobotics 2026 06 14
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "dma.h"

/* USER CODE BEGIN 0 */
/* USER CODE END 0 */

/*----------------------------------------------------------------------------*/
/* Configure DMA                                                              */
/*----------------------------------------------------------------------------*/

/* USER CODE BEGIN 1 */
/* USER CODE END 1 */

/**
  * Enable DMA controller clock
  */
void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();

  // ВИПРАВЛЕНО: Обов'язково вмикаємо тактування другого контролера DMA2,
  // оскільки швидкісна периферія (наприклад, майбутній Ethernet/Екран) може використовувати його канали
  __HAL_RCC_DMA2_CLK_ENABLE();

  /* DMA interrupt init */

  /* ВИПРАВЛЕНО КОЛІЗІЮ ПРІОРИТЕТУ ДЛЯ МІКРОФОНА (I2S2 RX) */
  /* Зміщено на безпечний пріоритет 6 (нижче ніж максимальний syscall ОС дорівнює 5),
     це повністю ліквідує мікро-тріск звуку та заїкання планувальника FreeRTOS */
  //HAL_NVIC_SetPriority(DMA1_Stream3_IRQn, 6, 0);
  //HAL_NVIC_EnableIRQ(DMA1_Stream3_IRQn);

  /* ВИПРАВЛЕНО ПРИМУСОВО: Пріоритет 6 ліквідує зависання планувальника FreeRTOS */
    HAL_NVIC_SetPriority(DMA1_Stream3_IRQn, 6, 0);
    HAL_NVIC_EnableIRQ(DMA1_Stream3_IRQn);

    /* Пріоритет DMA ЦАП навушників */
    HAL_NVIC_SetPriority(DMA1_Stream5_IRQn, 6, 0);
    HAL_NVIC_EnableIRQ(DMA1_Stream5_IRQn);

}

/* USER CODE BEGIN 2 */
/* USER CODE END 2 */
