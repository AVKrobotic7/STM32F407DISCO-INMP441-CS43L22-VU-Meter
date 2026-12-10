// AVKrobotics 2026 - OPTICAL FIBER NETWORK TASK
#include "net_task.h"
#include <string.h>

osThreadId_t NetTaskHandle = NULL;
//osMessageQueueId_t audioNetQueueHandle = NULL;
extern osMessageQueueId_t audioNetQueueHandle; //

// Локальний мережевий буфер (розмір 256 сэмплів моно, що приходить від мікрофона)
static int16_t LocalNetBuffer[256];

/**
 * @brief  Задача оптичного трансивера (Above Normal Priority)
 *         Поки що пуста пересилка, яка забирає дані з черги мікрофона
 */
void vNetTask(void *argument) {
    // Етап 1: Штучна затримка на старті (чекаємо підняття оптичного лінку PHY LAN8720)
    osDelay(2000); 

    /* ТУТ У МАЙБУТНЬОМУ БУДЕ ІНІЦІАЛІЗАЦІЯ СОКЕТА LwIP */
    // struct netconn *conn = netconn_new(NETCONN_UDP);

    for(;;) {
        // Задача засинає та очікує свіжі PCM дані звуку з черги від задачі мікрофона.
        // osWaitForever гарантує 0% витрат ресурсів CPU, поки немає звуку.
        if (audioNetQueueHandle != NULL) {
            osStatus_t status = osMessageQueueGet(audioNetQueueHandle, LocalNetBuffer, NULL, osWaitForever);

            if (status == osOK) {
                /* --- ПОКА ПУСТАЯ ЗАДАЧА ПЕРЕСЫЛКИ --- */
                // Семпли звуку успішно скопійовані в масив LocalNetBuffer.
                // Зараз вони доступні для аналізу чи відправки.
                
                // ТУТ У МАЙБУТНЬОМУ БУДЕ ВИКЛИК СТРІМІНГУ В ОПТИКУ:
                // struct netbuf *buf = netbuf_new();
                // netbuf_ref(buf, LocalNetBuffer, sizeof(LocalNetBuffer));
                // netconn_send(conn, buf);
                // netbuf_delete(buf);
                
                // Швидкий тест: миготимо зеленим світлодіодом (PD12) в такт приходу пакетів
                // HAL_GPIO_TogglePin(GPIOD, GPIO_PIN_12);
            }
        } else {
            // Безпечна затримка-затвор, якщо чергу ще не створено диспетчером
            osDelay(10);
        }
    }
}

/**
 * @brief  Функція зовнішньої реєстрації задачі в системі FreeRTOS
 */
void NetTask_Register(void) {
    const osThreadAttr_t netTask_attributes = {
        .name = "NetTask",
        .stack_size = 1024 * 4, // 4KB стеку — з запасом під мережевий стек LwIP
        .priority = (osPriority_t) osPriorityAboveNormal, // Пріоритет вищий за екран, але нижчий за мікрофон
    };
    NetTaskHandle = osThreadNew(vNetTask, NULL, &netTask_attributes);
}
