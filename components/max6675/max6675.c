/**
 * @file max6675.c
 * @brief Implementación de las funciones de comunicación con el MAX6675.
 */

#include "max6675.h"
#include <math.h> 
#include <string.h> 

static const char *TAG = "MAX6675";

esp_err_t max6675_init(spi_host_device_t host_id, int cs_io, max6675_dev_t *out_dev)
{
    if (out_dev == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    // Configuración específica del MAX6675
    spi_device_interface_config_t devcfg = {
        .clock_speed_hz = 1000000, // MAX6675 soporta hasta 4 MHz. Usamos 1 MHz.
        .mode = 0,                 // Modo SPI 0 (CPOL=0, CPHA=0)
        .spics_io_num = cs_io,     // Pin Chip Select
        .queue_size = 7,           // Capacidad de la cola de transacciones
    };

    // Agregar el dispositivo al bus
    esp_err_t ret = spi_bus_add_device(host_id, &devcfg, &out_dev->spi_handle);
    
    if (ret != ESP_OK) {
        logger_log(LOG_ERROR, TAG, "No se pudo inicializar el dispositivo SPI (Error: 0x%X)", ret);
        return ret;
    } 

    logger_log(LOG_INFO, TAG, "Sensor inicializado en GPIO CS: %d", cs_io);
    return ESP_OK;
}

float max6675_read_celsius(max6675_dev_t *dev)
{
    if (dev == NULL || dev->spi_handle == NULL) {
        return NAN;
    }

    uint8_t rx_data[2]; 
    spi_transaction_t t;
    
    memset(&t, 0, sizeof(t));       
    t.length = 16;                  // El MAX6675 envía 16 bits de datos
    t.rxlength = 16;                
    t.rx_buffer = rx_data;          

    // spi_device_transmit maneja el ciclo de CS automáticamente
    esp_err_t ret = spi_device_transmit(dev->spi_handle, &t);

    if (ret != ESP_OK) {
        logger_log(LOG_ERROR, TAG, "Fallo en transacción SPI (0x%X)", ret);
        return NAN;
    }

    // Convertir de Big-Endian a entero de 16 bits
    uint16_t raw_data = ((uint16_t)rx_data[0] << 8) | rx_data[1];

    // Verificar el bit D2 (Input Open): Si es 1, el termopar está desconectado
    if (raw_data & 0x0004) {
        logger_log(LOG_WARNING, TAG, "Termopar desconectado");
        return NAN;
    }

    /**
     * Formato de datos MAX6675:
     * D15: Dummy (0)
     * D14-D3: Datos de temperatura (12 bits)
     * D2: Estado del termopar (1 = Abierto)
     * D1: Identificador del dispositivo
     * D0: Tri-state
     */
    raw_data >>= 3; // Desplazar para obtener solo los bits de temperatura (D14-D3)

    // El factor de conversión es de 0.25°C por cada unidad
    return (float)raw_data * 0.25f;
}

esp_err_t max6675_deinit(max6675_dev_t *dev) {
    if (dev->spi_handle == NULL) return ESP_OK;
    
    esp_err_t ret = spi_bus_remove_device(dev->spi_handle);
    if (ret == ESP_OK) {
        dev->spi_handle = NULL;
    }
    return ret;
}