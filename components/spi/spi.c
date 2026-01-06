#include <stdio.h>
#include "spi.h"

#define PIN_NUM_HSPI_SCLK 14
#define PIN_NUM_HSPI_MISO 12
#define PIN_NUM_HSPI_MOSI 13
#define HSPI_SPIHOST SPI2_HOST

#define PIN_NUM_VSPI_MISO 19
#define PIN_NUM_VSPI_SCLK 18
#define PIN_NUM_VSPI_MOSI 23
#define VSPI_SPIHOST SPI3_HOST

void hspi_bus_init() {
    spi_bus_config_t buscfg = {
        .miso_io_num = PIN_NUM_HSPI_MISO,
        .mosi_io_num = PIN_NUM_HSPI_MOSI,
        .sclk_io_num = PIN_NUM_HSPI_SCLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 0,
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
