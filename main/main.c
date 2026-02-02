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
#include "driver/gpio.h"
#include "esp_timer.h"
#include <time.h>    
#include <sys/time.h>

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
#include "global_config.h"

/* --- Definiciones y Macros --- */
#define PIN_CS_MAX6675_1    5
#define PIN_DHT_1           23
#define PIN_DHT_2           22
#define PIN_DHT_3           4
#define PIN_DHT_4           33
#define PIN_DHT_5           14
#define PIN_BOTON_CONFIG    34

#define AP_SSID             "ESP32_Secador_AP"
#define AP_PASSWORD         "123456789"
#define LOG_FILE_PATH       "/sdcard/logs/system.log"

static const char *TAG = "MAIN_APP";

/* --- Variables Globales de Control --- */
static volatile system_state_t current_state = STATE_WAITING_CONFIG;

static config_params_t sys_config = {
    .sampling_ms = 5000, 
    .total_samples = 100,
    .on_config = true
};

static device_context_t system_ctx = { 
    .config = &sys_config, 
    .state = &current_state
};

static max6675_dev_t max6675_1;
static dht_sensor_t dht_1, dht_2, dht_3, dht_4, dht_5;

/* --- Prototipos de Funciones de Ciclo de Vida --- */
static void sys_lifecycle_init_hardware(void);
static void sys_lifecycle_start_sensors(void);
static void sys_lifecycle_stop_sensors(void);
static void sys_lifecycle_mantain_sd(void);
static void init_button_34_interrupt(void);
static void stop_server_connection(void); 
static void restart_server_connection(void);
static void sys_check_config_flag(void);

/**
 * @brief Realiza la lectura de todos los sensores configurados.
 */
static void perform_sampling_cycle(int cycle_num) {

    // 2. Realizar todas las lecturas primero (en RAM)
    float t_max = max6675_read_celsius(&max6675_1);
    float t1 = dht_get_temperature(&dht_1), h1 = dht_get_humidity(&dht_1);
    float t2 = dht_get_temperature(&dht_2), h2 = dht_get_humidity(&dht_2);
    float t3 = dht_get_temperature(&dht_3), h3 = dht_get_humidity(&dht_3);
    float t4 = dht_get_temperature(&dht_4), h4 = dht_get_humidity(&dht_4);
    float t5 = dht_get_temperature(&dht_5), h5 = dht_get_humidity(&dht_5);

    // 3. Crear un BUFFER grande para enviar todo de un solo golpe
    // Esto reduce el estrés en la SD de 6-7 aperturas/cierres de archivo a solo 1.
    char csv_buffer[256];
    snprintf(csv_buffer, sizeof(csv_buffer), 
             "%.2f;%.2f;%.2f;%.2f;%.2f;%.2f;%.2f;%.2f;%.2f;%.2f;%.2f",
             t_max, t1, h1, t2, h2, t3, h3, t4, h4, t5, h5);

    // 4. Una única llamada al logger
    logger_csv_data("%s", csv_buffer);
    
    logger_log(LOG_DEBUG, TAG, "Muestreo %d completado y enviado a cola", cycle_num);
}

void app_main(void) {
    logger_init();
    sys_lifecycle_init_hardware();
    

    while (1) {
        sys_lifecycle_mantain_sd();
        
        switch (current_state) {
            
            case STATE_WAITING_CONFIG:
                vTaskDelay(pdMS_TO_TICKS(2000)); 
                break;

            case STATE_CALIBRATION:
                logger_log(LOG_INFO, TAG, "Estado: CALIBRACION");
                sys_config.on_config = false;
                stop_server_connection();
                sys_lifecycle_start_sensors();
                
                for (int i = 0; i < sys_config.total_samples; i++) {
                    perform_sampling_cycle(i + 1);
                    sys_check_config_flag();
                    vTaskDelay(pdMS_TO_TICKS(sys_config.sampling_ms));
                    if (current_state != STATE_CALIBRATION) break;
                }
                sys_lifecycle_stop_sensors();
                restart_server_connection();
                current_state = STATE_WAITING_CONFIG;
                break;

            case STATE_OPERATION:
                logger_log(LOG_INFO, TAG, "Estado: OPERACION (PID)");
                sys_lifecycle_start_sensors();
                
                // Bucle de operación PID infinito hasta cambio de estado
                while (current_state == STATE_OPERATION) {
                    perform_sampling_cycle(0);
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
    
    setenv("TZ", "EST5EDT,M3.2.0,M11.1.0", 1); 
    tzset();
    logger_log(LOG_INFO, TAG, "Zona horaria configurada.");

    hspi_bus_init(); // Bus SD
    vspi_bus_init(); // Bus Sensores

    init_button_34_interrupt();
    if (sd_manager_init_and_mount() == ESP_OK) {
        sys_config.sd_present = true;
        logger_set_sd_enabled(true, LOG_FILE_PATH);
    }

    wifi_init_softap(AP_SSID, AP_PASSWORD);
    start_webserver(&system_ctx);
    SetUnitSystem(SI);
}

/** 
 * @brief Deinizializa la red wifi y el webserver para liberar recursos
 */
static void stop_server_connection(void) {
    logger_log(LOG_INFO, TAG, "Iniciando secuencia de apagado de red...");
    
    // 1. Detener Servidor PRIMERO
    if (stop_webserver() != ESP_OK) {
        logger_log(LOG_ERROR, TAG, "Fallo crítico al detener servidor");
    }

    // 2. Detener Wi-Fi
    if (wifi_stop_softap() != ESP_OK) {
        logger_log(LOG_ERROR, TAG, "Fallo crítico al detener Wi-Fi");
    }
    
    logger_log(LOG_INFO, TAG, "Red apagada. Ahorro de energía activo.");
}

/**
 * @brief Reinicia la conectividad tras un apagado previo.
 */
static void restart_server_connection(void) {
    // 1. Reinicializar Wi-Fi (Asegúrate de que wifi_init_softap maneje esp_netif_init)
    wifi_init_softap(AP_SSID, AP_PASSWORD);

    // 2. Iniciar servidor
    start_webserver(&system_ctx);
    
    logger_log(LOG_INFO, TAG, "Sistema de red reestablecido.");
}

/**
 * @brief Activa los drivers de los sensores
 */
static void sys_lifecycle_start_sensors(void) {
    max6675_init(SPI3_HOST, PIN_CS_MAX6675_1, &max6675_1);
    dht_init(&dht_1, PIN_DHT_1, DHT_TYPE_AM2301);
    dht_init(&dht_2, PIN_DHT_2, DHT_TYPE_AM2301);
    dht_init(&dht_3, PIN_DHT_3, DHT_TYPE_AM2301);
    dht_init(&dht_4, PIN_DHT_4, DHT_TYPE_AM2301);
    dht_init(&dht_5, PIN_DHT_5, DHT_TYPE_AM2301);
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
 * @brief Checkea la bandera y ejecuta las acciones
 */
static void sys_check_config_flag(void) {
    static bool last_net_state = true;

    if (sys_config.on_config && !last_net_state) {
        logger_log(LOG_INFO, TAG, "Habilitando configuración (WiFi ON)...");
        restart_server_connection();
        last_net_state = true;
    } else if (!sys_config.on_config && last_net_state) {
        logger_log(LOG_INFO, TAG, "Iniciando modo operación (WiFi OFF)...");
        stop_server_connection();
        last_net_state = false;
    }
}

/**
 * @brief Gestiona la salud de la tarjeta SD y reintentos.
 */
static void sys_lifecycle_mantain_sd(void) {
    static uint32_t last_check = 0;
    uint32_t now = xTaskGetTickCount() * portTICK_PERIOD_MS;
    
    sys_check_config_flag();

    if (!sd_manager_is_ready() && (now - last_check > 30000)) {
        last_check = now;
        if (sd_manager_reconnect() == ESP_OK) {
            logger_set_sd_enabled(true, LOG_FILE_PATH);
            sys_config.sd_present=true;
        }
    }
}

/**
 * @brief Ejecuta el interrupt
 */
static void IRAM_ATTR gpio_isr_handler(void* arg) {
    static uint64_t last_isr_time = 0;
    uint64_t now = esp_timer_get_time(); // Tiempo en microsegundos

    // Debounce: 250ms
    if (now - last_isr_time > 250000) {
        sys_config.on_config = !sys_config.on_config;
    }
    last_isr_time = now;
}

static void init_button_34_interrupt(void) {
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << PIN_BOTON_CONFIG),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,    
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE       // Se activa cuando el botón cierra a GND
    };
    gpio_config(&io_conf);

    // Instalar el servicio de ISR y añadir el manejador
    gpio_install_isr_service(0);
    gpio_isr_handler_add(PIN_BOTON_CONFIG, gpio_isr_handler, (void*) PIN_BOTON_CONFIG);
}