#ifndef SPI_H
#define SPI_H
#include <stdint.h>
#include "driver/spi_master.h"
#include "esp_err.h"
#include "logs.h"

/**
 * @brief Inicializa el bus SPI para las termocuplas
 *        (Inicializa el bus en los pines del VSPI)
 */
void spi_bus_init(void);

#endif // SPI_H