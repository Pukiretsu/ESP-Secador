/**
 * @file spi.h
 * @brief Gestor de buses SPI para el sistema ESP32.
 * * Este módulo centraliza la inicialización de los buses SPI2 (HSPI) y SPI3 (VSPI).
 * SPI2 está destinado al almacenamiento (SD Card) y SPI3 a la adquisición de datos (MAX6675).
 * * @author Angel Gonzalez (Pukiretsu)
 * @date 2026
 */

#ifndef SPI_H
#define SPI_H

#include "esp_err.h"
#include "driver/spi_master.h"
#include "logs.h"

/**
 * @brief Inicializa el bus SPI2 (HSPI) con los pines configurados para la SD.
 * * Configura MISO, MOSI y SCLK. Habilita DMA automáticamente.
 */
void hspi_bus_init(void);

/**
 * @brief Inicializa el bus SPI3 (VSPI) con los pines configurados para los MAX6675.
 * * Configura MISO, MOSI y SCLK. Habilita DMA automáticamente.
 */
void vspi_bus_init(void);

/**
 * @brief Libera los recursos asociados al bus SPI3 (VSPI).
 */
void vspi_bus_deinit(void);

/**
 * @brief Libera los recursos asociados al bus SPI2 (HSPI).
 */
void hspi_bus_deinit(void);

#endif // SPI_H