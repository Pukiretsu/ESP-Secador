#include <stdio.h>
#include <string.h>

#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "logs.h"
#include "benchmark.h"
#include "psychrolib.h"
#include "spi.h"


void app_main(void)
{
    logger_init();
    spi_bus_init();
    SetUnitSystem(SI);

    logger_log(LOG_INFO, " -- Sistema iniciado.");
    logger_log(LOG_DEBUG, "Free heap: %d.", esp_get_free_heap_size());

    start_benchmark();
    // Procesos xd
    stop_benchmark();

    logger_log(LOG_INFO, "Reinicio del ESP-32 en 60 segundos.");
    vTaskDelay(pdMS_TO_TICKS(60000));
    esp_restart();
}
