/**
 * @file DHT_manager.h
 * @author Tu Nombre / Proyecto
 * @brief Librería para sensores DHT11 y AM2301 (DHT21/DHT22) usando ESP-IDF.
 * @version 1.1
 * @date 2024
 * * @copyright Copyright (c) 2024
 */

#ifndef DHT_MANAGER_H
#define DHT_MANAGER_H

#include "driver/gpio.h"
#include "esp_err.h"

/** * @brief Define los tipos de sensores soportados por el driver.
 */
typedef enum {
    DHT_TYPE_11,    /**< Sensor DHT11 estándar (azul) */
    DHT_TYPE_AM2301 /**< Sensor AM2301/DHT21/DHT22 (blanco o negro con cables) */
} dht_type_t;

/**
 * @brief Estructura de control del sensor.
 */
typedef struct {
    gpio_num_t pin;          /**< Pin GPIO al que está conectado el sensor */
    dht_type_t type;         /**< Tipo de sensor configurado */
    int64_t last_read_time;  /**< Marca de tiempo de la última lectura exitosa */
    uint8_t data[5];         /**< Buffer de datos crudos recibidos (40 bits) */
    bool last_result;        /**< Resultado de la última operación de lectura */
} dht_sensor_t;

/**
 * @brief Inicializa el pin GPIO y la configuración del sensor.
 * * Configura el pin en modo Open Drain con resistencia de pull-up interna activa.
 * * @param sensor Puntero a la estructura dht_sensor_t.
 * @param pin Número de GPIO (ej. GPIO_NUM_4).
 * @param type Tipo de sensor (DHT_TYPE_11 o DHT_TYPE_AM2301).
 */
void dht_init(dht_sensor_t *sensor, gpio_num_t pin, dht_type_t type);

/**
 * @brief Realiza la lectura de datos crudos desde el sensor.
 * * Esta función maneja el protocolo de "one-wire" de los sensores DHT,
 * incluyendo la señal de inicio y la validación por checksum.
 * * @note Respeta un intervalo mínimo de 2 segundos entre lecturas.
 * @param sensor Puntero a la estructura dht_sensor_t.
 * @return true Si la lectura fue exitosa y el checksum es correcto.
 * @return false Si hubo timeout o error de datos.
 */
bool dht_read(dht_sensor_t *sensor);

/**
 * @brief Obtiene la temperatura procesada.
 * * @param sensor Puntero a la estructura dht_sensor_t.
 * @return float Valor en grados Celsius. Retorna -99.0f en caso de error.
 */
float dht_get_temperature(dht_sensor_t *sensor);

/**
 * @brief Obtiene la humedad relativa procesada.
 * * @param sensor Puntero a la estructura dht_sensor_t.
 * @return float Porcentaje de humedad relativa. Retorna -99.0f en caso de error.
 */
float dht_get_humidity(dht_sensor_t *sensor);

#endif // DHT_MANAGER_H