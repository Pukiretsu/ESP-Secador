/**
 * @file http_server.h
 * @brief API para la gestión del servidor Web embebido.
 * * Proporciona funciones para iniciar un servidor HTTP básico que permite
 * la visualización de datos y el estado del sistema mediante peticiones GET.
 * * @author Angel Gonzalez (Pukiretsu)
 * @date 2026
 */

#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H

#include "esp_err.h"
#include "global_config.h"

/**
 * @brief Inicia el servidor HTTP y registra las rutas disponibles.
 * * Configura el servidor en el puerto 80 por defecto y registra los 
 * endpoints
 * * @return 
 * - ESP_OK: Servidor iniciado con éxito.
 * * @return
 * - ESP_FAIL: Error crítico al iniciar el servicio.
 */
esp_err_t start_webserver(device_context_t *device_ctx);

/**
 * @brief Detiene el servidor HTTP y libera los recursos.
 * * @return 
 * - ESP_OK: Servidor detenido con exito.
 * * @return
 * - ESP_FAIL: Error al detener el servidor.
 */
esp_err_t stop_webserver(void);

#endif // HTTP_SERVER_H