#include <stdio.h>
#include "spi.h"

#define PIN_NUM_MISO 18
#define PIN_NUM_MOSI 23
#define PIN_NUM_CLK  19
#define SPIHOST SPI3_HOST

void spi_bus_init() {
    spi_bus_config_t buscfg = {
        .miso_io_num = PIN_NUM_MISO,
        .mosi_io_num = PIN_NUM_MOSI,
        .sclk_io_num = PIN_NUM_CLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 0,
    };

    esp_err_t ret = spi_bus_initialize(SPIHOST, &buscfg, SPI_DMA_CH_AUTO);

    if (ret != ESP_OK) {
        logger_log(LOG_ERROR, "Error al inicializar el bus SPI:");
        logger_log(LOG_ERROR, "%d", ret);
    } else {
        logger_log(LOG_INFO, "Bus SPI iniciado. pines: MISO %d MOSI %d CLK %d", PIN_NUM_MISO, PIN_NUM_MOSI, PIN_NUM_CLK);
    }
}
