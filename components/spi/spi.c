/**
 * @file spi.c
 * @brief Implementación de la inicialización de buses SPI físicos.
 */

#include "spi.h"
#include <stdio.h>

/** @brief Pines para SPI2 (HSPI) - Uso: Tarjeta SD */
#define PIN_NUM_HSPI_MISO 27
#define PIN_NUM_HSPI_MOSI 26
#define PIN_NUM_HSPI_SCLK 25
#define HSPI_SPIHOST      SPI2_HOST

/** @brief Pines para SPI3 (VSPI) - Uso: Sensores MAX6675 */
#define PIN_NUM_VSPI_MISO 19
#define PIN_NUM_VSPI_MOSI 23
#define PIN_NUM_VSPI_SCLK 18
#define VSPI_SPIHOST      SPI3_HOST

static const char *TAG = "SPI_BUS";



void hspi_bus_init(void) {
    spi_bus_config_t buscfg = {
        .miso_io_num = PIN_NUM_HSPI_MISO,
        .mosi_io_num = PIN_NUM_HSPI_MOSI,
        .sclk_io_num = PIN_NUM_HSPI_SCLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4000,
    };

    esp_err_t ret = spi_bus_initialize(HSPI_SPIHOST, &buscfg, SPI_DMA_CH_AUTO);

    if (ret != ESP_OK) {
        logger_log(LOG_ERROR, TAG, "Fallo al iniciar SPI2 (HSPI): %s", esp_err_to_name(ret));
    } else {
        logger_log(LOG_INFO, TAG, "Bus SPI2 iniciado (MISO:%d, MOSI:%d, SCLK:%d)", 
                   PIN_NUM_HSPI_MISO, PIN_NUM_HSPI_MOSI, PIN_NUM_HSPI_SCLK);
    }
}

void vspi_bus_init(void) {
    spi_bus_config_t buscfg = {
        .miso_io_num = PIN_NUM_VSPI_MISO,
        .mosi_io_num = PIN_NUM_VSPI_MOSI,
        .sclk_io_num = PIN_NUM_VSPI_SCLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 0, // Tamaño por defecto
    };

    esp_err_t ret = spi_bus_initialize(VSPI_SPIHOST, &buscfg, SPI_DMA_CH_AUTO);

    if (ret != ESP_OK) {
        logger_log(LOG_ERROR, TAG, "Fallo al iniciar SPI3 (VSPI): %s", esp_err_to_name(ret));
    } else {
        logger_log(LOG_INFO, TAG, "Bus SPI3 iniciado (MISO:%d, MOSI:%d, SCLK:%d)", 
                   PIN_NUM_VSPI_MISO, PIN_NUM_VSPI_MOSI, PIN_NUM_VSPI_SCLK);
    }
}

void vspi_bus_deinit(void) {
    esp_err_t ret = spi_bus_free(VSPI_SPIHOST);
    if (ret == ESP_OK) {
        logger_log(LOG_INFO, TAG, "Bus VSPI liberado con éxito");
    } else {
        logger_log(LOG_ERROR, TAG, "No se pudo liberar VSPI: %s", esp_err_to_name(ret));
    }
}

void hspi_bus_deinit(void) {
    esp_err_t ret = spi_bus_free(HSPI_SPIHOST);
    if (ret == ESP_OK) {
        logger_log(LOG_INFO, TAG, "Bus HSPI liberado con éxito");
    } else {
        logger_log(LOG_ERROR, TAG, "No se pudo liberar HSPI: %s", esp_err_to_name(ret));
    }
}