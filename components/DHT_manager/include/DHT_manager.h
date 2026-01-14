#ifndef DHT_MANAGER_H
#define DHT_MANAGER_H

#include <stdint.h>
#include <stdbool.h>
#include "driver/gpio.h"

/** @brief Valor de retorno para indicar que se excedió el tiempo de espera del sensor. */
#define DHT11_TIMEOUT UINT32_MAX

/**
 * @brief Estructura de control para el sensor DHT11.
 * Almacena la configuración del pin y los últimos datos leídos.
 */
typedef struct {
    gpio_num_t pin;          /**< Pin GPIO de la placa conectado al sensor */
    uint8_t data[5];         /**< Buffer de 40 bits recibidos del sensor (5 bytes) */
    int64_t last_read_time;  /**< Timestamp de la última lectura exitosa en microsegundos */
    bool last_result;        /**< Almacena el estado de la última lectura (true si fue exitosa) */
} dht11_t;

/**
 * @brief Inicializa el pin GPIO y la estructura del sensor.
 * * @param sensor Puntero a la estructura dht11_t.
 * @param pin    Número de GPIO a utilizar (ej. GPIO_NUM_4).
 */
void dht11_init(dht11_t *sensor, gpio_num_t pin);

/**
 * @brief Realiza la comunicación de bajo nivel con el sensor para obtener datos.
 * * @note Esta función respeta el intervalo mínimo de 2 segundos entre lecturas.
 * Si se llama antes, devolverá el último resultado guardado.
 * * @param sensor Puntero a la estructura del sensor.
 * @return true  Si la lectura y el checksum fueron correctos.
 * @return false Si hubo timeout o error de suma de verificación.
 */
bool dht11_read(dht11_t *sensor);

/**
 * @brief Obtiene el valor de temperatura de la última lectura.
 * * @param sensor Puntero a la estructura del sensor.
 * @return float Valor en grados Celsius.
 */
float dht11_get_temperature(dht11_t *sensor);

/**
 * @brief Obtiene el valor de humedad de la última lectura.
 * * @param sensor Puntero a la estructura del sensor.
 * @return float Valor en porcentaje de humedad relativa (0-100%).
 */
float dht11_get_humidity(dht11_t *sensor);

#endif /* DHT_MANAGER_H */