/**
 * @file sd_card_manager.h
 * @brief API para la gestión de archivos en tarjeta SD mediante FatFS y SPI.
 * * Este módulo abstrae la inicialización de la tarjeta SD y las operaciones
 * comunes de lectura/escritura de archivos.
 * * @author Angel Gonzalez (Pukiretsu)
 * @date 2026
 */

#ifndef SD_CARD_MANAGER_H
#define SD_CARD_MANAGER_H

#include "esp_err.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

/**
 * @brief Estados posibles del sistema de archivos SD.
 */
typedef enum {
    SD_STATE_NOT_INITIALIZED, /**< Driver no cargado */
    SD_STATE_MOUNTED,         /**< Funcionando correctamente */
    SD_STATE_ERROR,           /**< Fallo de hardware o comunicación */
    SD_STATE_UNMOUNTED        /**< Desmontado intencionalmente */
} sd_state_t;

/**
 * @brief Intenta tomar el control de la SD.
 * @param timeout_ms Tiempo máximo de espera en milisegundos.
 * @return true si obtuvo el bloqueo, false si falló el tiempo de espera.
 */
bool sd_manager_lock(uint32_t timeout_ms);

/**
 * @brief Libera el control de la SD.
 */
void sd_manager_unlock(void);

/**
 * @brief Obtiene el estado actual de la tarjeta SD.
 * @return sd_state_t Estado global.
 */
sd_state_t sd_manager_get_state(void);

/**
 * @brief Verifica si la SD está lista para operaciones de E/S.
 * @return true si el estado es SD_STATE_MOUNTED.
 */
bool sd_manager_is_ready(void);

/**
 * @brief Intenta recuperar la conexión con la tarjeta SD si está en estado de error.
 * @return esp_err_t ESP_OK si se logró remontar, error en caso contrario.
 */
esp_err_t sd_manager_reconnect(void);

/**
 * @brief Inicializa el hardware SDMMC/SDSPI y monta el sistema de archivos FatFS.
 * * @return 
 * - ESP_OK: Montaje exitoso.
 * - Otros: Fallo en la comunicación SPI o estructura de archivos dañada.
 */
esp_err_t sd_manager_init_and_mount(void);

/**
 * @brief Desmonta el sistema de archivos y libera los recursos de la tarjeta.
 * * @return ESP_OK si el proceso finalizó correctamente.
 */
esp_err_t sd_manager_unmount_and_deinit(void);

/**
 * @brief Sobrescribe o crea un archivo con el contenido proporcionado.
 * * @param path Ruta absoluta del archivo (ej: "/sdcard/data.txt").
 * @param content Cadena de caracteres a escribir.
 * @return ESP_OK si la escritura fue exitosa.
 * @return ESP_NOT_FOUND si no hay permisos de escritura.
 */
esp_err_t sd_manager_write_file(const char *path, const char *content);

/**
 * @brief Añade una línea al final de un archivo existente (Append).
 * * @param path Ruta absoluta del archivo.
 * @param content Contenido a anexar.
 * @return ESP_OK si tuvo éxito, o el código de error de FatFS/SPI.
 */
esp_err_t sd_manager_append_file(const char *path, const char *content);

/**
 * @brief Lee el contenido de un archivo y lo almacena en un buffer dinámico.
 * * @param path Ruta absoluta del archivo.
 * @param out_buffer Puntero donde se almacenará la dirección de la memoria asignada.
 * @note El usuario DEBE liberar esta memoria usando free().
 * @param max_len Cantidad máxima de bytes a leer del archivo.
 * @return true si la lectura fue exitosa.
 */
bool sd_manager_read_file(const char *path, char **out_buffer, size_t max_len);

#endif // SD_CARD_MANAGER_H