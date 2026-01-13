#ifndef SD_CARD_MANAGER_H
#define SD_CARD_MANAGER_H

#include "esp_err.h"
#include <stdbool.h>

/**
 * @brief Inicializa el bus SPI dedicado y monta el sistema de archivos FatFS en la tarjeta SD.
 *
 * @return ESP_OK si la operación es exitosa.
 */
esp_err_t sd_manager_init_and_mount(void);

/**
 * @brief Desmonta el sistema de archivos FatFS y libera los recursos de la tarjeta SD.
 *
 * @return ESP_OK si la operación es exitosa.
 */
esp_err_t sd_manager_unmount_and_deinit(void);

/**
 * @brief Escribe contenido en un archivo en la tarjeta SD. Si el archivo no existe, lo crea.
 *
 * @param path Ruta del archivo (ej: "/sdcard/log/data.txt").
 * @param content Contenido a escribir.
 * @return true si la escritura fue exitosa, false en caso contrario.
 */
bool sd_manager_write_file(const char *path, const char *content);

/**
 * @brief Lee todo el contenido de un archivo en la tarjeta SD.
 *
 * @param path Ruta del archivo.
 * @param out_buffer Puntero al buffer donde se almacenará el contenido leído. 
 * NOTA: El usuario debe liberar este buffer con free() después de usarlo.
 * @param max_len Máximo número de bytes a leer.
 * @return true si la lectura fue exitosa, false en caso contrario.
 */
bool sd_manager_read_file(const char *path, char **out_buffer, size_t max_len);

/**
 * @brief Añade una línea de contenido al final de un archivo existente. Si el archivo no existe, lo crea.
 *
 * @param path Ruta del archivo.
 * @param content Contenido a añadir.
 * @return true si la operación fue exitosa, false en caso contrario.
 */
bool sd_manager_append_file(const char *path, const char *content);

#endif // SD_CARD_MANAGER_H