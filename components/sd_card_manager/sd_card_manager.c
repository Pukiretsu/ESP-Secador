#include "sd_card_manager.h"


#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"

#include "logs.h"
#include <sys/stat.h>
#include <string.h>
#include <stdlib.h>

#define MOUNT_POINT "/sdcard"

#define SD_SPI_HOST     SPI2_HOST 
#define SD_PIN_NUM_CS   32

static sdmmc_card_t *s_card = NULL; 
static sdmmc_host_t s_host = SDSPI_HOST_DEFAULT(); // SDSPI por defecto

esp_err_t sd_manager_init_and_mount(void)
{
    logger_log(LOG_INFO, "Montando Tarjeta SD usando SDSPI...");
    
    // Configuración del Host SD (SDSPI_HOST_DEFAULT ya usa SPI2_HOST por defecto,
    // pero lo forzaremos para estar seguros).
    // Nota: El bus SPI (spi_bus_initialize) debe haber sido llamado previamente.
    s_host.slot = SD_SPI_HOST;
    s_host.max_freq_khz = 5000;
    
    // Configuración de FatFS
    const esp_vfs_fat_sdmmc_mount_config_t mount_config = {
        .format_if_mount_failed = false,
        .max_files = 5,
        .allocation_unit_size = 16 * 1024
    };
    
    // Configuración del Dispositivo SPI (Slot)
    sdspi_device_config_t slot_config = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot_config.host_id = SD_SPI_HOST;
    slot_config.gpio_cs = SD_PIN_NUM_CS;
    slot_config.host_id = s_host.slot;

    // Montar el sistema de archivos (Usando la función específica SDSPI)
    esp_err_t ret = esp_vfs_fat_sdspi_mount(MOUNT_POINT, &s_host, &slot_config, &mount_config, &s_card);

    if (ret != ESP_OK) {
        logger_log(LOG_ERROR, "Fallo al montar la tarjeta SD (%s)", esp_err_to_name(ret));
        return ret;
    } 
    
    logger_log(LOG_INFO, "Filesystem montado en %s", MOUNT_POINT);
    sdmmc_card_print_info(stdout, s_card);
    
    return ESP_OK;
}

esp_err_t sd_manager_unmount_and_deinit(void)
{
    logger_log(LOG_INFO, "Desmontando Tarjeta SD...");
    
    if (s_card == NULL) {
        logger_log(LOG_ERROR, "Tarjeta ya desmontada o no inicializada.");
        return ESP_OK;
    }
    
    // Desmontar FatFS y liberar la estructura sdmmc_card_t
    esp_err_t ret = esp_vfs_fat_sdcard_unmount(MOUNT_POINT, s_card);
    if (ret != ESP_OK) {
        logger_log(LOG_ERROR, "Error al desmontar FatFS: %s", esp_err_to_name(ret));
    }
    s_card = NULL;

    // No liberamos el bus SPI aquí (host.slot) ya que es gestionado externamente
    // por la función que llama a spi_bus_initialize y spi_bus_free.

    logger_log(LOG_INFO, "Tarjeta SD desmontada y recursos liberados.");
    return ret;
}

bool sd_manager_write_file(const char *path, const char *content)
{
    logger_log(LOG_INFO, "Escribiendo en archivo: %s", path);
    
    // Abrir o crear archivo en modo escritura "w"
    FILE *f = fopen(path, "w");
    if (f == NULL) {
        logger_log(LOG_ERROR, "Fallo al abrir el archivo para escritura");
        return false;
    }
    
    fprintf(f, "%s", content);
    fclose(f);
    logger_log(LOG_INFO, "Escritura completada.");
    return true;
}

bool sd_manager_append_file(const char *path, const char *content)
{
    logger_log(LOG_INFO, "Añadiendo contenido a archivo: %s", path);
    
    FILE *f = fopen(path, "a");
    if (f == NULL) {
        logger_log(LOG_ERROR, "Fallo al abrir el archivo para añadir contenido");
        return false;
    }
    
    // Escribir el contenido, seguido de un salto de línea
    fprintf(f, "%s\n", content);
    fclose(f);
    logger_log(LOG_INFO, "Contenido añadido.");
    return true;
}


bool sd_manager_read_file(const char *path, char **out_buffer, size_t max_len)
{
    logger_log(LOG_INFO, "Leyendo archivo: %s", path);
    
    // Abrir archivo
    FILE *f = fopen(path, "r");
    if (f == NULL) {
        logger_log(LOG_ERROR, "Fallo al abrir el archivo para lectura");
        *out_buffer = NULL;
        return false;
    }
    
    // Obtener el tamaño del archivo
    struct stat st;
    if (stat(path, &st) != 0) {
        logger_log(LOG_ERROR, "Fallo al obtener el tamaño del archivo");
        fclose(f);
        *out_buffer = NULL;
        return false;
    }
    
    size_t file_size = st.st_size;
    if (file_size > max_len) {
        file_size = max_len; // Leer solo hasta el máximo permitido
        logger_log(LOG_ERROR, "El archivo es más grande que max_len. Leyendo solo %zu bytes.", file_size);
    }

    // Asignar memoria dinámica
    *out_buffer = (char*)malloc(file_size + 1); // +1 para el terminador nulo '\0'
    if (*out_buffer == NULL) {
        logger_log(LOG_ERROR, "Fallo al asignar memoria");
        fclose(f);
        return false;
    }

    // Leer contenido
    size_t read_bytes = fread(*out_buffer, 1, file_size, f);
    if (read_bytes != file_size) {
        logger_log(LOG_ERROR, "Solo se leyeron %zu de %zu bytes.", read_bytes, file_size);
    }
    (*out_buffer)[read_bytes] = '\0'; // Asegurar el terminador nulo

    fclose(f);
    logger_log(LOG_INFO, "Lectura completada. Bytes leídos: %zu", read_bytes);
    return true;
}