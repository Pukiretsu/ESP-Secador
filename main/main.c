/**
 * @file main.c
 * @brief Orquestador basado en FSM para el sistema de secado y adquisición.
 * * Gestiona la transición entre los estados de Configuración, Calibración 
 * y Operación, administrando el ciclo de vida de los periféricos.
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

/* --- Definiciones y Macros --- */
#define PIN_CS_MAX6675_1    5
#define PIN_DHT_1           33
#define PIN_DHT_2           4
#define PIN_DHT_3           22
#define PIN_DHT_4           23

#define AP_SSID             "ESP32_Secador_AP"
#define AP_PASSWORD         "123456789"
#define LOG_FILE_PATH       "/sdcard/logs/system.log"

static const char *TAG = "MAIN_APP";

/**
 * @brief Estados globales del sistema.
 */
typedef enum {
    STATE_WAITING_CONFIG, /**< Servidor web activo, esperando parámetros */
    STATE_CALIBRATION,    /**< Muestreo de caracterización sin control PID */
    STATE_OPERATION       /**< Ejecución activa con control PID y registro */
} system_state_t;

/**
 * @brief Parámetros de operación configurables via Web.
 */
typedef struct {
    float pid_kp;
    float pid_ki;
    float pid_kd;
    uint32_t sampling_ms;
    uint32_t total_samples;
    bool sd_present;
} config_params_t;

/* --- Variables Globales de Control --- */
static system_state_t current_state = STATE_WAITING_CONFIG;
static config_params_t sys_config = { .sampling_ms = 5000, .total_samples = 100 };
static max6675_dev_t max6675_1;
static dht11_t dht_1, dht_2, dht_3, dht_4;

/* --- Prototipos de Funciones de Ciclo de Vida --- */
static void sys_lifecycle_init_hardware(void);
static void sys_lifecycle_start_sensors(void);
static void sys_lifecycle_stop_sensors(void);
static void sys_lifecycle_mantain_sd(void);


/**
 * @brief Realiza la lectura de todos los sensores configurados.
 */
static void perform_sampling_cycle(int cycle_num) {
    float temp_max = max6675_read_celsius(&max6675_1);
    logger_log(LOG_INFO, TAG, "Ciclo %d | MAX6675: %.2f °C", cycle_num, temp_max);

    vTaskDelay(pdMS_TO_TICKS(1000));
    logger_log(LOG_INFO, TAG, "S1: %.2f°C %.2f%% | S2: %.2f°C %.2f%%", 
               dht11_get_temperature(&dht_1), dht11_get_humidity(&dht_1),
               dht11_get_temperature(&dht_2), dht11_get_humidity(&dht_2));
}

void app_main(void) {
    logger_init();
    sys_lifecycle_init_hardware();
    

    while (1) {
        sys_lifecycle_mantain_sd();
        switch (current_state) {
            
            case STATE_WAITING_CONFIG:
                logger_log(LOG_INFO, TAG, "Estado: ESPERANDO CONFIGURACION...");
                vTaskDelay(pdMS_TO_TICKS(10000)); 
                break;

            case STATE_CALIBRATION:
                logger_log(LOG_INFO, TAG, "Estado: CALIBRACION");
                sys_lifecycle_start_sensors();
                
                for (int i = 0; i < sys_config.total_samples; i++) {
                    perform_sampling_cycle(i + 1);
                    sys_lifecycle_mantain_sd();
                    vTaskDelay(pdMS_TO_TICKS(sys_config.sampling_ms));
                    
                    if (current_state != STATE_CALIBRATION) break;
                }
                
                sys_lifecycle_stop_sensors();
                current_state = STATE_WAITING_CONFIG;
                break;

            case STATE_OPERATION:
                logger_log(LOG_INFO, TAG, "Estado: OPERACION (PID)");
                sys_lifecycle_start_sensors();
                
                // Bucle de operación PID infinito hasta cambio de estado
                while (current_state == STATE_OPERATION) {
                    perform_sampling_cycle(0);
                    // TODO: Lógica de PID aquí...
                    vTaskDelay(pdMS_TO_TICKS(sys_config.sampling_ms));
                }
                
                sys_lifecycle_stop_sensors();
                break;
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

/* --- Implementación de Funciones de Ciclo de Vida --- */

/**
 * @brief Inicializa NVS, Buses SPI y conectividad básica.
 */
static void sys_lifecycle_init_hardware(void) {
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    hspi_bus_init(); // Bus SD
    vspi_bus_init(); // Bus Sensores

    if (sd_manager_init_and_mount() == ESP_OK) {
        logger_set_sd_enabled(true, LOG_FILE_PATH);
    }

    wifi_init_softap(AP_SSID, AP_PASSWORD);
    start_webserver();
    SetUnitSystem(SI);
}

/**
 * @brief Activa los drivers de los sensores
 */
static void sys_lifecycle_start_sensors(void) {
    max6675_init(SPI3_HOST, PIN_CS_MAX6675_1, &max6675_1);
    dht11_init(&dht_1, PIN_DHT_1);
    dht11_init(&dht_2, PIN_DHT_2);
    dht11_init(&dht_3, PIN_DHT_3);
    dht11_init(&dht_4, PIN_DHT_4);
    logger_log(LOG_INFO, TAG, "Drivers de sensores inicializados.");
}

/**
 * @brief Libera recursos de sensores y detiene cronómetros.
 */
static void sys_lifecycle_stop_sensors(void) {
    max6675_deinit(&max6675_1);
    logger_log(LOG_WARNING, TAG, "Drivers de sensores liberados.");
}

/**
 * @brief Gestiona la salud de la tarjeta SD y reintentos.
 */
static void sys_lifecycle_mantain_sd(void) {
    static uint32_t last_check = 0;
    uint32_t now = xTaskGetTickCount() * portTICK_PERIOD_MS;

    if (!sd_manager_is_ready() && (now - last_check > 30000)) {
        last_check = now;
        if (sd_manager_reconnect() == ESP_OK) {
            logger_set_sd_enabled(true, LOG_FILE_PATH);
        }
    }
}