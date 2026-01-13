#include <stdio.h>
#include <string.h>
#include <math.h>

#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_netif.h"
#include "nvs_flash.h"

#include "logs.h"
#include "spi.h"
#include "sd_card_manager.h"
#include "benchmark.h"
#include "psychrolib.h"
#include "max6675.h"
#include "wifi_manager.h"
#include "http_server.h"

#define PIN_CS_MAX6675_1 5
#define PIN_CS_MAX6675_2 21

#define AP_SSID         "ESP32_SoftAP_Server"
#define AP_PASSWORD     "123456789"

max6675_dev_t max6675K_1;

void max6675_reader_task(max6675_dev_t *termoCouple)
{
    float temp_c;

    temp_c = max6675_read_celsius(termoCouple);

    if (isnan(temp_c)) {
        logger_log(LOG_ERROR, "MAX6675: Error de lectura o Termopar Desconectado.");
    } else {
        logger_log(LOG_INFO,"MAX6675: Temperatura = %.2f °C", temp_c);
    }    
}

void app_main(void)
{
    esp_err_t ret;
    int delay_secs = 10;
    logger_init();

    start_benchmark();
    vspi_bus_init(); // Inicia el bus para la SD
    hspi_bus_init();

    ret = sd_manager_init_and_mount();
    if (ret != ESP_OK) {
        logger_log(LOG_ERROR, "No es posible iniciar sin SD.");
        while(1){
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }

    /* ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
      ESP_ERROR_CHECK(nvs_flash_erase());
      ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    wifi_init_softap(AP_SSID, AP_PASSWORD);

    vTaskDelay(pdMS_TO_TICKS(2000));

    start_webserver(); */

    if (max6675_init(SPI3_HOST, PIN_CS_MAX6675_1, &max6675K_1) != ESP_OK) {
        logger_log(LOG_ERROR, "Error fatal no se pudo inicializar el dispositivo");
        return;
    }

    SetUnitSystem(SI);

    logger_log(LOG_INFO, " -- Sistema iniciado.");
    logger_log(LOG_DEBUG, "Free heap: %d.", esp_get_free_heap_size());

    logger_log(LOG_INFO, "Muestras tomadas cada %d segundos.",delay_secs);

    for (int8_t i = 0; i < 100; i++)
    {
        max6675_reader_task(&max6675K_1);
        vTaskDelay(pdMS_TO_TICKS(delay_secs*1000));
    }
    
    ret = sd_manager_unmount_and_deinit();
    if (ret == ESP_OK) {
        logger_log(LOG_ERROR, "Algo ocurrio con la SD");
        while(1){
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }
    
    stop_benchmark();
}


