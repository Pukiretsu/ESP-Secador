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
#include "DHT_manager.h"
#include "wifi_manager.h"
#include "http_server.h"

#define PIN_CS_MAX6675_1 5
#define PIN_CS_MAX6675_2 21

#define PIN_DHT_1 33
#define PIN_DHT_2 4
#define PIN_DHT_3 22
#define PIN_DHT_4 23

#define AP_SSID         "ESP32_SoftAP_Server"
#define AP_PASSWORD     "123456789"

max6675_dev_t max6675K_1, max6675K_2;
dht11_t dht11_1, dht11_2, dht11_3, dht11_4; 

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

void dht11_reader_task(dht11_t *dht_sensor){
    float temp_c, humidity;
    
    temp_c = dht11_get_temperature(dht_sensor);
    humidity = dht11_get_humidity(dht_sensor);

    if (isnan(temp_c) && isnan(humidity)) {
        logger_log(LOG_ERROR, "DHT11: Error haciendo lecturas sensor %d", dht_sensor->pin);
    } else {
        logger_log(LOG_INFO,"DHT11:Sensor: %d >> Temperatura = %.2f °C | Humedad %.2f", 
            dht_sensor->pin,
            temp_c, 
            humidity);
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

    ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
      ESP_ERROR_CHECK(nvs_flash_erase());
      ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    wifi_init_softap(AP_SSID, AP_PASSWORD);

    vTaskDelay(pdMS_TO_TICKS(2000));

    start_webserver();

    if (max6675_init(SPI3_HOST, PIN_CS_MAX6675_1, &max6675K_1) != ESP_OK) {
        logger_log(LOG_ERROR, "Error fatal no se pudo inicializar el dispositivo | MAX6675K_1");
        return;
    }

    dht11_init(&dht11_1, PIN_DHT_1);
    dht11_init(&dht11_2, PIN_DHT_2);
    dht11_init(&dht11_3, PIN_DHT_3);
    dht11_init(&dht11_4, PIN_DHT_4);

    if (!dht11_read(&dht11_1)) {
        logger_log(LOG_ERROR, "Error fatal no se pudo inicializar el dispositivo | DHT11_1");
    }
    if (!dht11_read(&dht11_2)) {
        logger_log(LOG_ERROR, "Error fatal no se pudo inicializar el dispositivo | DHT11_2");
    }
    if (!dht11_read(&dht11_3)) {
        logger_log(LOG_ERROR, "Error fatal no se pudo inicializar el dispositivo | DHT11_3");
    }
    if (!dht11_read(&dht11_4)) {
        logger_log(LOG_ERROR, "Error fatal no se pudo inicializar el dispositivo | DHT11_4");
    }

    SetUnitSystem(SI);

    logger_log(LOG_INFO, " -- Sistema iniciado.");
    logger_log(LOG_DEBUG, "Free heap: %d.", esp_get_free_heap_size());

    logger_log(LOG_INFO, "Muestras tomadas cada %d segundos.",delay_secs);

    for (int8_t i = 0; i < 100; i++)
    {
        max6675_reader_task(&max6675K_1);
        vTaskDelay(pdMS_TO_TICKS(2000));
        dht11_reader_task(&dht11_1);
        vTaskDelay(pdMS_TO_TICKS(2000));
        dht11_reader_task(&dht11_2);
        vTaskDelay(pdMS_TO_TICKS(2000));
        dht11_reader_task(&dht11_3);
        vTaskDelay(pdMS_TO_TICKS(2000));
        dht11_reader_task(&dht11_4);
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


