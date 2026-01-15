/**
 * @file main.c
 * @brief Orquestador principal del sistema de adquisición de datos.
 * * Este programa inicializa periféricos, monta el sistema de archivos, 
 * levanta el servidor web y gestiona el bucle de lectura de sensores.
 */

#include <stdio.h>
#include <string.h>
#include <math.h>
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"

// Componentes del sistema
#include "logs.h"
#include "spi.h"
#include "sd_card_manager.h"
#include "benchmark.h"
#include "psychrolib.h"
#include "max6675.h"
#include "DHT_manager.h"
#include "wifi_manager.h"
#include "http_server.h"

/** @brief Configuración de Hardware y Red */
#define PIN_CS_MAX6675_1    5
#define PIN_DHT_1           33
#define PIN_DHT_2           4
#define PIN_DHT_3           22
#define PIN_DHT_4           23

#define AP_SSID             "ESP32_SoftAP_Server"
#define AP_PASSWORD         "123456789"
#define LOG_FILE_PATH       "/sdcard/logs/system.log"

static const char *TAG = "MAIN APP";

/** @brief Handles de dispositivos */
static max6675_dev_t max6675K_1;
static dht11_t dht11_1, dht11_2, dht11_3, dht11_4; 

/**
 * @brief Realiza la lectura del termopar y reporta resultados.
 */
static void process_max6675_reading(max6675_dev_t *dev) {
    float temp = max6675_read_celsius(dev);
    if (isnan(temp)) {
        logger_log(LOG_ERROR, TAG, "MAX6675: Error de lectura o desconectado");
    } else {
        logger_log(LOG_INFO, TAG, "MAX6675: Temp = %.2f °C", temp);
    }
}

/**
 * @brief Realiza la lectura del sensor DHT y reporta resultados.
 */
static void process_dht_reading(dht11_t *sensor, const char* label) {
    float temp = dht11_get_temperature(sensor);
    float hum = dht11_get_humidity(sensor);

    if (isnan(temp) || isnan(hum)) {
        logger_log(LOG_ERROR, TAG, "DHT11 [%s]: Fallo en lectura", label);
    } else {
        logger_log(LOG_INFO, TAG, "DHT11 [%s]: %.2f °C | %.2f %% HR", label, temp, hum);
    }
}

void app_main(void) {
    // 1. Inicializar sistema de logs (CRÍTICO)
    logger_init();
    logger_log(LOG_INFO, TAG, "Iniciando sistema...");

    // 2. Inicializar NVS (Requerido para Wi-Fi)
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // 3. Hardware: Buses SPI
    hspi_bus_init(); // Bus para la SD (SPI2)
    vspi_bus_init(); // Bus para Sensores (SPI3)

    // 4. Almacenamiento
    if (sd_manager_init_and_mount() == ESP_OK) {
        logger_set_sd_enabled(true, LOG_FILE_PATH);
        logger_log(LOG_INFO, TAG, "Registro en SD activado en: %s", LOG_FILE_PATH);
    } else {
        logger_log(LOG_ERROR, TAG, "Error crítico: No se puede continuar sin SD");
        return; // Detener inicio si la SD es obligatoria
    }

    // 5. Conectividad y Servidor
    wifi_init_softap(AP_SSID, AP_PASSWORD);
    vTaskDelay(pdMS_TO_TICKS(1000));
    start_webserver();

    // 6. Inicialización de Sensores
    start_benchmark();
    
    // MAX6675 en SPI3_HOST (VSPI)
    if (max6675_init(SPI3_HOST, PIN_CS_MAX6675_1, &max6675K_1) != ESP_OK) {
        logger_log(LOG_ERROR, TAG, "Fallo al iniciar MAX6675");
    }

    // DHT Sensors
    dht11_init(&dht11_1, PIN_DHT_1);
    dht11_init(&dht11_2, PIN_DHT_2);
    dht11_init(&dht11_3, PIN_DHT_3);
    dht11_init(&dht11_4, PIN_DHT_4);

    // Configuración Psychrolib
    SetUnitSystem(SI);

    logger_log(LOG_INFO, TAG, "Muestreo iniciado. Memoria libre: %u bytes", (unsigned int)esp_get_free_heap_size());

    // 7. Bucle Principal de Muestreo
    for (int i = 0; i < 10; i++) {
        process_max6675_reading(&max6675K_1);
        
        // El DHT11 es lento, requiere pausas entre lecturas
        vTaskDelay(pdMS_TO_TICKS(2000));
        process_dht_reading(&dht11_1, "S1");
        
        vTaskDelay(pdMS_TO_TICKS(2000));
        process_dht_reading(&dht11_2, "S2");

        vTaskDelay(pdMS_TO_TICKS(2000));
        process_dht_reading(&dht11_3, "S3");

        vTaskDelay(pdMS_TO_TICKS(2000));
        process_dht_reading(&dht11_4, "S4");

        logger_log(LOG_DEBUG, TAG, "Ciclo %d completado", i + 1);
        vTaskDelay(pdMS_TO_TICKS(10000)); // Espera de 10 segundos para el siguiente ciclo
    }
    
    logger_set_sd_enabled(false, NULL);
    logger_flush();
    
    ret = sd_manager_unmount_and_deinit();
    if (ret != ESP_OK) {
        printf("Error final al desmontar SD\n");
    }
    max6675_deinit(&max6675K_1);
    vspi_bus_deinit();
    hspi_bus_deinit();

    logger_log(LOG_INFO, TAG, "Sistema detenido de forma segura.");
    
    stop_benchmark();

    while(1) {
        vTaskDelay(portMAX_DELAY);
    }
}