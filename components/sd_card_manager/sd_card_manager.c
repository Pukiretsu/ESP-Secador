/**
 * @file sd_card_manager.c
 * @brief Implementación de las funciones de gestión de tarjeta SD.
 */

#include "sd_card_manager.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "logs.h"
#include <sys/stat.h>
#include <string.h>
#include <stdlib.h>

/** @brief Punto de montaje raíz en el VFS. */
#define MOUNT_POINT "/sdcard"
/** @brief Host SPI utilizado para la comunicación. */
#define SD_SPI_HOST     SPI2_HOST 
/** @brief GPIO asignado al Chip Select de la SD. */
#define SD_PIN_NUM_CS   32

/** @brief Tag de identificación para los logs del módulo. */
static const char *TAG = "SD_CARD";

/** @brief Estructura que describe la tarjeta montada. */
static sdmmc_card_t *s_card = NULL; 

/** @brief Configuración del host SDSPI. */
static sdmmc_host_t s_host = SDSPI_HOST_DEFAULT();



esp_err_t sd_manager_init_and_mount(void)
{
    logger_log(LOG_INFO, TAG, "Iniciando montaje de SD vía SDSPI...");
    
    s_host.slot = SD_SPI_HOST;
    s_host.max_freq_khz = 400;
    
    const esp_vfs_fat_sdmmc_mount_config_t mount_config = {
        .format_if_mount_failed = false,
        .max_files = 5,
        .allocation_unit_size = 16 * 1024
    };
    
    sdspi_device_config_t slot_config = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot_config.host_id = SD_SPI_HOST;
    slot_config.gpio_cs = SD_PIN_NUM_CS;

    esp_err_t ret = esp_vfs_fat_sdspi_mount(MOUNT_POINT, &s_host, &slot_config, &mount_config, &s_card);

    if (ret != ESP_OK) {
        logger_log(LOG_ERROR, TAG, "Error al montar: %s", esp_err_to_name(ret));
        return ret;
    } 
    
    logger_log(LOG_INFO, TAG, "SD montada con éxito en %s", MOUNT_POINT);
    return ESP_OK;
}

esp_err_t sd_manager_unmount_and_deinit(void)
{
    if (s_card == NULL) {
        logger_log(LOG_WARNING, TAG, "La tarjeta no está montada.");
        return ESP_ERR_INVALID_STATE;
    }
    
    esp_err_t ret = esp_vfs_fat_sdcard_unmount(MOUNT_POINT, s_card);
    if (ret != ESP_OK) {
        logger_log(LOG_ERROR, TAG, "Error al desmontar FatFS.");
    }
    
    s_card = NULL;
    logger_log(LOG_INFO, TAG, "Tarjeta SD desmontada.");
    return ret;
}

bool sd_manager_write_file(const char *path, const char *content)
{
    FILE *f = fopen(path, "w");
    if (f == NULL) {
        logger_log(LOG_ERROR, TAG, "No se pudo abrir %s para escritura", path);
        return false;
    }
    
    fprintf(f, "%s", content);
    fclose(f);
    return true;
}

/**
 * @brief Añade contenido al final de un archivo.
 */
esp_err_t sd_manager_append_file(const char *path, const char *content)
{
    if (s_card == NULL) return ESP_ERR_INVALID_STATE;

    FILE *f = fopen(path, "a");
    if (f == NULL) {
        // Podría ser que la tarjeta se desconectó físicamente
        return ESP_FAIL; 
    }
    
    int res = fprintf(f, "%s", content);
    fclose(f);

    return (res < 0) ? ESP_FAIL : ESP_OK;
}

bool sd_manager_read_file(const char *path, char **out_buffer, size_t max_len)
{
    *out_buffer = NULL; // Inicialización de seguridad

    FILE *f = fopen(path, "r");
    if (f == NULL) {
        logger_log(LOG_ERROR, TAG, "No se pudo abrir %s para lectura", path);
        return false;
    }
    
    struct stat st;
    if (stat(path, &st) != 0) {
        logger_log(LOG_ERROR, TAG, "No se pudo obtener metadatos de %s", path);
        fclose(f);
        return false;
    }
    
    // Calcular tamaño real a leer
    size_t file_size = (st.st_size > max_len) ? max_len : st.st_size;

    *out_buffer = (char*)malloc(file_size + 1);
    if (*out_buffer == NULL) {
        logger_log(LOG_ERROR, TAG, "Fallo de memoria al leer archivo de %zu bytes", file_size);
        fclose(f);
        return false;
    }

    size_t read_bytes = fread(*out_buffer, 1, file_size, f);
    (*out_buffer)[read_bytes] = '\0';

    fclose(f);
    logger_log(LOG_DEBUG, TAG, "Leídos %zu bytes del archivo %s", read_bytes, path);
    return true;
}