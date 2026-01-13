#include <stdio.h>
#include "spi.h"

#define PIN_NUM_HSPI_MISO 27
#define PIN_NUM_HSPI_MOSI 26
#define PIN_NUM_HSPI_SCLK 25
#define HSPI_SPIHOST SPI2_HOST // Bus Modulo SD

#define PIN_NUM_VSPI_MISO 19
#define PIN_NUM_VSPI_SCLK 18
#define PIN_NUM_VSPI_MOSI 23
#define VSPI_SPIHOST SPI3_HOST // Bus Para dispositivos MAX6675 (Termocuplas)

void hspi_bus_init() {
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
        logger_log(LOG_ERROR, "Error al inicializar el bus SPI2:");
        logger_log(LOG_ERROR, "%d", ret);
    } else {
        logger_log(LOG_INFO, "Bus SPI2 iniciado. pines: MISO %d MOSI %d CLK %d", PIN_NUM_HSPI_MISO, PIN_NUM_HSPI_MOSI, PIN_NUM_HSPI_SCLK);
    }
}

void vspi_bus_init() {
    spi_bus_config_t buscfg = {
        .miso_io_num = PIN_NUM_VSPI_MISO,
        .mosi_io_num = PIN_NUM_VSPI_MOSI,
        .sclk_io_num = PIN_NUM_VSPI_SCLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 0,
    };

    esp_err_t ret = spi_bus_initialize(VSPI_SPIHOST, &buscfg, SPI_DMA_CH_AUTO);

    if (ret != ESP_OK) {
        logger_log(LOG_ERROR, "Error al inicializar el bus SPI3:");
        logger_log(LOG_ERROR, "%d", ret);
    } else {
        logger_log(LOG_INFO, "Bus SPI3 iniciado. pines: MISO %d MOSI %d CLK %d", PIN_NUM_VSPI_MISO, PIN_NUM_VSPI_MOSI, PIN_NUM_VSPI_SCLK);
    }
}

void vspi_bus_deinit() {
    spi_bus_free(VSPI_HOST);
    logger_log(LOG_INFO, "Bus VSPI liberado");
}

void hspi_bus_deinit() {
    spi_bus_free(HSPI_HOST);
    logger_log(LOG_INFO, "Bus HSPI liberado");
}