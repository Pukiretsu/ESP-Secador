#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H

#include "esp_err.h"


/**
 * @brief Inicializa el servidor HTTP.
 *
 * @return ESP_OK si la inicialización es exitosa, un código de error en caso contrario.
 */
esp_err_t start_webserver(void);

#endif // HTTP_SERVER_H