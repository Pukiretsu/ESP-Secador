#ifndef MAX6675_H
#define MAX6675_H

#include <stdint.h>
#include "driver/spi_master.h"
#include "esp_err.h"
#include "logs.h"

// Estructura del dispositivo para mantener el handle SPI
typedef struct {
    spi_device_handle_t spi_handle;
} max6675_dev_t;

// -- API PUBLICA --

/**
 * @brief Inicializa el MAX6675 y lo añade al bus SPI.
 * @param host_id ID del host SPI (e.g., SPI3_HOST para VSPI).
 * @param cs_io Pin GPIO para Chip Select.
 * @param out_dev Handle del dispositivo MAX6675 inicializado.
 * @return ESP_OK si la inicialización es exitosa.
 */
esp_err_t max6675_init(spi_host_device_t host_id, int cs_io, max6675_dev_t *out_dev);

/**
 * @brief Lee la temperatura en grados Celsius.
 * @param dev Puntero a la estructura del dispositivo MAX6675.
 * @return Temperatura en °C. Devuelve NAN o un valor de error (-100) si el termopar no está conectado.
 */
float max6675_read_celsius(max6675_dev_t *dev);

#endif // MAX6675_H