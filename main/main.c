#include <stdio.h>
#include <string.h>
#include <math.h>

#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "esp_netif.h"

#include "logs.h"
#include "spi.h"
#include "benchmark.h"
#include "psychrolib.h"
#include "max6675.h"
#include "wifi_manager.h"

#define MAX6675_CS_PIN 5
#define AP_SSID         "ESP32_SoftAP_Server"
#define AP_PASSWORD     "123456789"

max6675_dev_t max6675K_1;

void app_main(void)
{
    int delay_secs = 120;
    logger_init();

    start_benchmark();

    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
      nvs_flash_erase();
      ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    wifi_init_softap(AP_SSID, AP_PASSWORD);

    vTaskDelay(pdMS_TO_TICKS(2000));

    spi_bus_init();
    
    if (max6675_init(SPI3_HOST, MAX6675_CS_PIN, &max6675K_1) != ESP_OK) {
        logger_log(LOG_ERROR, "Error fatal no se pudo inicializar el dispositivo");
        return;
    }

    

    SetUnitSystem(SI);

    logger_log(LOG_INFO, " -- Sistema iniciado.");
    logger_log(LOG_DEBUG, "Free heap: %d.", esp_get_free_heap_size());

    
    logger_log(LOG_INFO, "Reinicio del ESP-32 en %d segundos.",delay_secs);
    stop_benchmark();
    wifi_stop_softap();
    vTaskDelay(pdMS_TO_TICKS(delay_secs*1000));
    esp_restart();
}

/*void max6675_reader_task(void)
{
    float temp_c;

    temp_c = max6675_read_celsius(&max6675K_1);

    if (isnan(temp_c)) {
        logger_log(LOG_ERROR, "MAX6675: Error de lectura o Termopar Desconectado.");
    } else {
        logger_log(LOG_INFO,"MAX6675: Temperatura = %.2f °C", temp_c);
    }    
}
*/