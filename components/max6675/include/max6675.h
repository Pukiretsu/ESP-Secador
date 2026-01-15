/**
 * @file max6675.h
 * @brief API para el sensor de temperatura MAX6675.
 * * Este módulo gestiona la lectura de termopares tipo K utilizando el bus SPI
 * de ESP-IDF. Requiere que el bus SPI haya sido inicializado previamente.
 * * @author Angel Gonzalez (Pukiretsu)
 * @date 2026
 */

#ifndef MAX6675_H
#define MAX6675_H

#include <stdint.h>
#include "driver/spi_master.h"
#include "esp_err.h"
#include "logs.h"

/**
 * @brief Estructura de contexto para el dispositivo MAX6675.
 */
typedef struct {
    spi_device_handle_t spi_handle; /**< Manejador SPI otorgado por el driver de ESP-IDF. */
} max6675_dev_t;

/**
 * @brief Inicializa el dispositivo MAX6675 y lo añade al bus SPI.
 * * @param host_id Identificador del bus SPI (ej. SPI2_HOST o SPI3_HOST).
 * @param cs_io Número del GPIO configurado como Chip Select (CS).
 * @param out_dev Puntero a la estructura donde se almacenará el contexto del dispositivo.
 * @return 
 * - ESP_OK: Inicialización exitosa.
 * - ESP_ERR_INVALID_ARG: Si el puntero out_dev es nulo.
 * - Otros: Códigos de error del driver SPI de ESP-IDF.
 */
esp_err_t max6675_init(spi_host_device_t host_id, int cs_io, max6675_dev_t *out_dev);

/**
 * @brief Realiza una lectura de temperatura del sensor.
 * * La función solicita 16 bits al MAX6675, verifica la presencia del termopar
 * y convierte el valor a grados Celsius.
 * * @param dev Puntero a la estructura del dispositivo previamente inicializado.
 * @return 
 * - Temperatura en grados Celsius (0.0 a 1024.0).
 * - NAN (math.h): Si el termopar está desconectado o hay un error de comunicación SPI.
 */
float max6675_read_celsius(max6675_dev_t *dev);

/**
 * @brief Libera el dispositivo MAX6675 del bus SPI.
 * @param dev Puntero a la estructura del dispositivo.
 * @return ESP_OK si se liberó correctamente.
 */
esp_err_t max6675_deinit(max6675_dev_t *dev);

#endif // MAX6675_H