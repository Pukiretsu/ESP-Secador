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
#include <errno.h>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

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

/** @brief Estado de la SD. */
static sd_state_t g_sd_state = SD_STATE_NOT_INITIALIZED;

/** @brief Handle del mutex */
static SemaphoreHandle_t sd_mutex = NULL;

/**
 * @brief Bloquea el control de la SD.
 */
bool sd_manager_lock(uint32_t timeout_ms) {
    if (sd_mutex == NULL) return false;
    return (xSemaphoreTake(sd_mutex, pdMS_TO_TICKS(timeout_ms)) == pdTRUE);
}

/**
 * @brief Libera el control de la SD.
 */
void sd_manager_unlock(void) {
    if (sd_mutex != NULL) {
        xSemaphoreGive(sd_mutex);
    }
}

/**
 * @brief Libera forzosamente el Mutex. 
 * Solo debe usarse en caso de errores críticos de reconexión.
 */
void sd_manager_force_unlock(void) {
    if (sd_mutex != NULL) {
        // xSemaphoreGive puede fallar si no somos los dueños, 
        // pero en un error crítico, queremos que esté libre.
        xSemaphoreGive(sd_mutex);
        logger_log(LOG_WARNING, TAG, "Mutex de SD liberado forzosamente.");
    }
}

sd_state_t sd_manager_get_state(void) {
    return g_sd_state;
}

bool sd_manager_is_ready(void) {
    return (g_sd_state == SD_STATE_MOUNTED);
}

esp_err_t sd_manager_reconnect(void) {
    if (g_sd_state == SD_STATE_MOUNTED) {
        return ESP_OK; 
    }

    logger_log(LOG_INFO, TAG, "Iniciando recuperación de tarjeta SD...");

    // DESBLOQUEO DE EMERGENCIA: 
    // Si la SD se cayó mientras alguien escribía, el mutex quedó tomado.
    // Intentamos liberarlo para que el proceso de montaje pueda usarlo.
    sd_manager_force_unlock();

    if (s_card != NULL) {
        // Intentamos desmontar lo que quede
        esp_vfs_fat_sdcard_unmount(MOUNT_POINT, s_card);
        s_card = NULL;
    }

    // 2. Intentar nuevo montaje
    esp_err_t ret = sd_manager_init_and_mount();

    if (ret == ESP_OK) {
        logger_log(LOG_INFO, TAG, "Reconexión exitosa.");
    } else {
        g_sd_state = SD_STATE_ERROR;
        logger_log(LOG_ERROR, TAG, "Reconexión fallida: %s", esp_err_to_name(ret));
    }

    return ret;
}

esp_err_t sd_manager_init_and_mount(void)
{
    logger_log(LOG_INFO, TAG, "Iniciando montaje de SD vía SDSPI...");

    // 1. Inicializar Mutex si es la primera vez
    if (sd_mutex == NULL) {
        sd_mutex = xSemaphoreCreateMutex();
        if (sd_mutex == NULL) {
            logger_log(LOG_ERROR, TAG, "No se pudo crear el Mutex de la SD");
            return ESP_ERR_NO_MEM;
        }
    }
    
    s_host.slot = SD_SPI_HOST;
    s_host.max_freq_khz = 5000;
    
    const esp_vfs_fat_sdmmc_mount_config_t mount_config = {
        .format_if_mount_failed = false,
        .max_files = 5,
        .allocation_unit_size = 16 * 1024
    };
    
    sdspi_device_config_t slot_config = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot_config.host_id = SD_SPI_HOST;
    slot_config.gpio_cs = SD_PIN_NUM_CS;

    // Bloqueamos durante el montaje por seguridad
    sd_manager_lock(portMAX_DELAY);
    esp_err_t ret = esp_vfs_fat_sdspi_mount(MOUNT_POINT, &s_host, &slot_config, &mount_config, &s_card);
    sd_manager_unlock();

    if (ret != ESP_OK) {
        g_sd_state = SD_STATE_ERROR;
        logger_log(LOG_ERROR, TAG, "Error al montar: %s", esp_err_to_name(ret));
        return ret;
    } 
    
    g_sd_state = SD_STATE_MOUNTED;
    logger_log(LOG_DEBUG, TAG, "SD montada con éxito en %s", MOUNT_POINT);
    return ESP_OK;
}

esp_err_t sd_manager_unmount_and_deinit(void)
{
    if (s_card == NULL) {
        logger_log(LOG_WARNING, TAG, "La tarjeta no está montada.");
        g_sd_state = SD_STATE_ERROR;
        return ESP_ERR_INVALID_STATE;
    }
    
    esp_err_t ret = esp_vfs_fat_sdcard_unmount(MOUNT_POINT, s_card);
    if (ret != ESP_OK) {
        logger_log(LOG_ERROR, TAG, "Error al desmontar FatFS.");
        g_sd_state = SD_STATE_ERROR;
    }
    
    s_card = NULL;
    g_sd_state = SD_STATE_UNMOUNTED;
    logger_log(LOG_INFO, TAG, "Tarjeta SD desmontada.");
    return ret;
}

esp_err_t sd_manager_write_file(const char *path, const char *content)
{
    if (s_card == NULL || !sd_manager_is_ready()) return ESP_ERR_INVALID_STATE;

    // Intentamos obtener el Mutex (espera de hasta 200ms)
    if (!sd_manager_lock(200)) {
        logger_log(LOG_ERROR, TAG, "SD ocupada: No se pudo escribir en %s", path);
        return ESP_ERR_TIMEOUT;
    }

    FILE *f = fopen(path, "w");
    if (f == NULL) {
        sd_manager_unlock(); // ¡Liberar siempre antes de salir!
        logger_log(LOG_ERROR, TAG, "No se pudo abrir %s para escritura", path);
        return ESP_ERR_NOT_FOUND;
    }
    
    fprintf(f, "%s", content);
    fclose(f);
    
    // Liberamos el recurso
    sd_manager_unlock();
    return ESP_OK;
}

/**
 * @brief Añade contenido al final de un archivo.
 */
esp_err_t sd_manager_append_file(const char *path, const char *content)
{
    if (s_card == NULL || !sd_manager_is_ready()) return ESP_ERR_INVALID_STATE;

    // Protegemos la escritura
    if (!sd_manager_lock(100)) return ESP_ERR_TIMEOUT; 

    FILE *f = fopen(path, "a");
    if (f == NULL) {
        sd_manager_unlock();
        if (errno == ENOENT) return ESP_ERR_NOT_FOUND;
        g_sd_state = SD_STATE_ERROR;
        return ESP_FAIL; 
    }
    
    int res = fprintf(f, "%s", content);
    fclose(f);
    sd_manager_unlock(); // Liberamos siempre después de cerrar el archivo

    if (res < 0) {
        g_sd_state = SD_STATE_ERROR;
        return ESP_FAIL;
    }
    return ESP_OK;
}

bool sd_manager_read_file(const char *path, char **out_buffer, size_t max_len)
{
    *out_buffer = NULL; 

    // Intentamos obtener el Mutex
    if (!sd_manager_lock(200)) {
        logger_log(LOG_ERROR, TAG, "SD ocupada: No se pudo leer %s", path);
        return false;
    }

    FILE *f = fopen(path, "r");
    if (f == NULL) {
        sd_manager_unlock();
        logger_log(LOG_ERROR, TAG, "No se pudo abrir %s para lectura", path);
        return false;
    }
    
    struct stat st;
    if (stat(path, &st) != 0) {
        fclose(f);
        sd_manager_unlock();
        return false;
    }
    
    size_t file_size = (st.st_size > max_len) ? max_len : st.st_size;

    *out_buffer = (char*)malloc(file_size + 1);
    if (*out_buffer == NULL) {
        fclose(f);
        sd_manager_unlock();
        return false;
    }

    size_t read_bytes = fread(*out_buffer, 1, file_size, f);
    (*out_buffer)[read_bytes] = '\0';

    fclose(f);
    sd_manager_unlock(); // Liberar después de cerrar el archivo
    
    return true;
}

/**
 * @brief Abre un archivo de la SD en modo lectura.
 * El llamador es responsable de cerrar el archivo con fclose().
 */
FILE* sd_manager_open_for_read(const char *filename) {
    if (!sd_manager_is_ready()) return NULL;

    char full_path[128];
    // Construimos la ruta completa usando el MOUNT_POINT de tu API
    snprintf(full_path, sizeof(full_path), "%s/%s", MOUNT_POINT, filename);

    FILE *f = fopen(full_path, "r");
    if (f == NULL) {
        logger_log(LOG_ERROR, TAG, "No se pudo abrir para lectura: %s", full_path);
    }
    return f;
}