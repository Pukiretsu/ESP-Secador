#include <stdio.h>
#include <string.h>
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "logs.h"

void app_main(void)
{
    logger_init();

    logger_log(LOG_INFO, "Sistema iniciado");
    logger_log(LOG_DEBUG, "Free heap: %d", esp_get_free_heap_size());

    while (1) {
        logger_log(LOG_WARNING, "Tarea principal viva");
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
