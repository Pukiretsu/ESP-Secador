/**
 * @file DHT_manager.c
 * @brief Implementación del driver para sensores de la familia DHT.
 */

#include "DHT_manager.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "rom/ets_sys.h"

/** @brief Tiempo mínimo entre lecturas (2 segundos) para evitar sobrecalentamiento del sensor */
#define MIN_INTERVAL 2000000 
/** @brief Valor de retorno para indicar timeout en la captura de pulsos */
#define DHT_TIMEOUT 0xFFFFFFFF

/**
 * @brief Mide la duración de un pulso en un nivel específico.
 * * @param pin GPIO del sensor.
 * @param level Nivel lógico a esperar (0 o 1).
 * @param timeout_us Tiempo máximo de espera en microsegundos.
 * @return uint32_t Duración del pulso o DHT_TIMEOUT si excede el tiempo.
 */
static uint32_t expect_pulse(gpio_num_t pin, uint32_t level, uint32_t timeout_us) {
    uint32_t start = (uint32_t)esp_timer_get_time();
    while (gpio_get_level(pin) == level) {
        if ((esp_timer_get_time() - start) > timeout_us) return DHT_TIMEOUT;
    }
    return (uint32_t)esp_timer_get_time() - start;
}

void dht_init(dht_sensor_t *sensor, gpio_num_t pin, dht_type_t type) {
    sensor->pin = pin;
    sensor->type = type;
    sensor->last_read_time = -MIN_INTERVAL;
    sensor->last_result = false;
    
    // Configuración inicial: Open Drain permite que el sensor y el ESP32 compartan la línea
    gpio_set_direction(pin, GPIO_MODE_INPUT_OUTPUT_OD);
    gpio_set_pull_mode(pin, GPIO_PULLUP_ONLY);
}

bool dht_read(dht_sensor_t *sensor) {
    int64_t now = esp_timer_get_time();
    
    // Si no ha pasado suficiente tiempo, devolvemos el último resultado almacenado
    if ((now - sensor->last_read_time) < MIN_INTERVAL) return sensor->last_result;
    
    sensor->last_read_time = now;
    for(int i = 0; i < 5; i++) sensor->data[i] = 0;

    // --- SEÑAL DE INICIO ---
    gpio_set_direction(sensor->pin, GPIO_MODE_OUTPUT);
    gpio_set_level(sensor->pin, 0);
    // 20ms es seguro para DHT11 (min 18ms) y AM2301 (min 1ms)
    vTaskDelay(pdMS_TO_TICKS(20)); 

    // Fase de respuesta: El sensor debe poner la línea en bajo y luego en alto
    gpio_set_direction(sensor->pin, GPIO_MODE_INPUT);
    esp_rom_delay_us(40); // Pequeña espera para estabilización

    if (expect_pulse(sensor->pin, 0, 100) == DHT_TIMEOUT) return (sensor->last_result = false);
    if (expect_pulse(sensor->pin, 1, 100) == DHT_TIMEOUT) return (sensor->last_result = false);

    // --- LECTURA DE LOS 40 BITS ---
    for (int i = 0; i < 40; i++) {
        uint32_t low_wait = expect_pulse(sensor->pin, 0, 100);
        uint32_t high_wait = expect_pulse(sensor->pin, 1, 100);
        
        if (low_wait == DHT_TIMEOUT || high_wait == DHT_TIMEOUT) return (sensor->last_result = false);

        sensor->data[i / 8] <<= 1;
        // En el protocolo DHT, un pulso alto largo (> bajo) indica un '1'
        if (high_wait > low_wait) { 
            sensor->data[i / 8] |= 1;
        }
    }

    // --- VALIDACIÓN CHECKSUM ---
    uint8_t checksum = (sensor->data[0] + sensor->data[1] + sensor->data[2] + sensor->data[3]) & 0xFF;
    if (sensor->data[4] == checksum) {
        return (sensor->last_result = true);
    }
    
    return (sensor->last_result = false);
}

float dht_get_temperature(dht_sensor_t *sensor) {
    if (!dht_read(sensor)) return -99.0f; 

    if (sensor->type == DHT_TYPE_11) {
        // Formato DHT11: [Byte 2 entero].[Byte 3 decimal]
        return (float)sensor->data[2] + (float)sensor->data[3] * 0.1f;
    } else {
        // Formato AM2301/DHT22: 16 bits combinados / 10
        float t = (float)((sensor->data[2] & 0x7F) << 8 | sensor->data[3]) * 0.1f;
        // Si el bit más significativo está activo, la temperatura es negativa
        if (sensor->data[2] & 0x80) t *= -1.0f; 
        return t;
    }
}

float dht_get_humidity(dht_sensor_t *sensor) {
    if (!dht_read(sensor)) return -99.0f;

    if (sensor->type == DHT_TYPE_11) {
        // Formato DHT11: [Byte 0 entero].[Byte 1 decimal]
        return (float)sensor->data[0] + (float)sensor->data[1] * 0.1f;
    } else {
        // Formato AM2301/DHT22: 16 bits combinados / 10
        return (float)((sensor->data[0] << 8) | sensor->data[1]) * 0.1f;
    }
}