#include "max6675.h"
#include <math.h> 
#include <string.h> 

esp_err_t max6675_init(spi_host_device_t host_id, int cs_io, max6675_dev_t *out_dev)
{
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
        logger_log(LOG_ERROR, "NO SE PUDO INICIALIZAR EL MAX6675");
        return ret;
    } 

    logger_log(LOG_INFO, "MAX6675 inicializado en el GPIO cs: %d.", cs_io);
    return ESP_OK;
}

float max6675_read_celsius(max6675_dev_t *dev)
{
    uint8_t rx_data[2]; // MAX6675 retorna 16 bits (2 bytes)
    float temp_celsius;

    spi_transaction_t t;
    memset(&t, 0, sizeof(t));       // Limpiar la estructura
    
    t.length = 16;                  // Leer 16 bits
    t.rxlength = 16;                // Esperar 16 bits de vuelta
    t.rx_buffer = rx_data;          // Buffer donde se guardarán los datos

    // NOTA: spi_device_transmit maneja automáticamente el pin CS (LOW -> HIGH)
    esp_err_t ret = spi_device_transmit(dev->spi_handle, &t);

    if (ret != ESP_OK) {
        logger_log(LOG_ERROR,"Fallo la lectura SPI del MAX6675.", ret);
        logger_log(LOG_ERROR,"%d", ret);
        return NAN;
    }

    // Los datos vienen en Big-Endian (MSB primero)
    uint16_t raw_data = (uint16_t)(rx_data[0] << 8) | rx_data[1];

    // Verificar el bit D2 (Termopar desconectado)
    if (raw_data & 0x4) {
        logger_log(LOG_WARNING,"Termopar no conectado (Bit D2 = 1)");
        return NAN;
    }

    // El resultado es el valor de 12 bits, bits D15-D3, en formato de 0.25°C por paso
    // Desplazar 3 bits a la derecha para eliminar D2 (Error), D1 (ID) y D0 (LSB)
    raw_data >>= 3; 

    // Multiplicar por 0.25 para obtener la temperatura en Celsius
    temp_celsius = (float)raw_data * 0.25f;

    return temp_celsius;
}