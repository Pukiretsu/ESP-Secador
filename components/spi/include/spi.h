#ifndef SPI_H
#define SPI_H
#include <stdint.h>
#include "driver/spi_master.h"
#include "esp_err.h"
#include "logs.h"

/**
 * @brief Inicializa el bus SPI2 (HSPI) destinado a la SD
 *        (Inicializa el bus en los pines del HSPI)
 */
void hspi_bus_init(void);


/**
 * @brief Inicializa el bus SPI3 (VSPI) destinado a las termocuplas
 *        (Inicializa el bus en los pines del VSPI)
 */
void vspi_bus_init(void);

/**
 * @brief Libera el bus SPI2 (HSPI)
 */
void hspi_bus_init(void);


/**
 * @brief Inicializa el bus SPI3
 */
void vspi_bus_init(void);

#endif // SPI_H