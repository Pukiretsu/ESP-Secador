#include "DHT_manager.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "rom/ets_sys.h"

#define MIN_INTERVAL 2000000 // 2 segundos en microsegundos

static uint32_t expect_pulse(gpio_num_t pin, uint32_t level, uint32_t timeout_us) {
    uint32_t start = esp_timer_get_time();
    while (gpio_get_level(pin) == level) {
        if ((esp_timer_get_time() - start) > timeout_us) return DHT11_TIMEOUT;
    }
    return esp_timer_get_time() - start;
}

void dht11_init(dht11_t *sensor, gpio_num_t pin) {
    sensor->pin = pin;
    sensor->last_read_time = -MIN_INTERVAL;
    gpio_set_direction(pin, GPIO_MODE_INPUT_OUTPUT_OD); // Open Drain para simular Pull-up
    gpio_set_pull_mode(pin, GPIO_PULLUP_ONLY);
}

bool dht11_read(dht11_t *sensor) {
    int64_t now = esp_timer_get_time();
    if ((now - sensor->last_read_time) < MIN_INTERVAL) return sensor->last_result;
    
    sensor->last_read_time = now;
    sensor->data[0] = sensor->data[1] = sensor->data[2] = sensor->data[3] = sensor->data[4] = 0;

    // Señal de inicio
    gpio_set_direction(sensor->pin, GPIO_MODE_OUTPUT);
    gpio_set_level(sensor->pin, 0);
    vTaskDelay(pdMS_TO_TICKS(20)); // DHT11 necesita al menos 18ms

    gpio_set_direction(sensor->pin, GPIO_MODE_INPUT);
    esp_rom_delay_us(40);

    // Esperar respuesta del sensor (80us LOW, 80us HIGH)
    if (expect_pulse(sensor->pin, 0, 100) == DHT11_TIMEOUT) return (sensor->last_result = false);
    if (expect_pulse(sensor->pin, 1, 100) == DHT11_TIMEOUT) return (sensor->last_result = false);

    // Leer 40 bits
    for (int i = 0; i < 40; i++) {
        uint32_t low_wait = expect_pulse(sensor->pin, 0, 100);
        uint32_t high_wait = expect_pulse(sensor->pin, 1, 100);
        
        if (low_wait == DHT11_TIMEOUT || high_wait == DHT11_TIMEOUT) return (sensor->last_result = false);

        sensor->data[i / 8] <<= 1;
        if (high_wait > low_wait) { // Si el pulso alto es más largo que el bajo, es un '1'
            sensor->data[i / 8] |= 1;
        }
    }

    // Checksum
    if (sensor->data[4] == ((sensor->data[0] + sensor->data[1] + sensor->data[2] + sensor->data[3]) & 0xFF)) {
        return (sensor->last_result = true);
    }
    return (sensor->last_result = false);
}

float dht11_get_temperature(dht11_t *sensor) {
    if (!dht11_read(sensor)) return -1.0f; // O valor de error
    return (float)sensor->data[2] + (float)sensor->data[3] * 0.1f;
}

float dht11_get_humidity(dht11_t *sensor) {
    if (!dht11_read(sensor)) return -1.0f;
    return (float)sensor->data[0] + (float)sensor->data[1] * 0.1f;
}