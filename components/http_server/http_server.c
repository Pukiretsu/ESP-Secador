/**
 * @file http_server.c
 * @brief Implementación de las rutas y lógica del servidor HTTP.
 */

#include "esp_http_server.h"
#include "http_server.h"
#include "logs.h"

/** @brief Tag de logs para el módulo del servidor */
static const char *TAG = "HTTP_SERVER";

/** @brief Handle global para controlar la instancia del servidor */
static httpd_handle_t server = NULL;

/**
 * @brief Handler para la ruta raíz (HTML).
 */
static esp_err_t root_get_handler(httpd_req_t *req)
{
    const char* resp_str = "<h1>ESP32 SoftAP Server</h1>"
                           "<p>Sistema de adquisicion de datos activo.</p>";
    httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

/**
 * @brief Handler para la ruta /info (JSON).
 */
static esp_err_t info_get_handler(httpd_req_t *req)
{
    const char* resp_str = "{\"device\":\"ESP32_Secador\",\"status\":\"online\"}";
    httpd_resp_set_type(req, "application/json");
    httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

/* Definición de URIs */
static const httpd_uri_t root = {
    .uri       = "/",
    .method    = HTTP_GET,
    .handler   = root_get_handler
};

static const httpd_uri_t info = {
    .uri       = "/info",
    .method    = HTTP_GET,
    .handler   = info_get_handler
};



esp_err_t start_webserver(void)
{
    if (server != NULL) {
        logger_log(LOG_WARNING, TAG, "El servidor ya se encuentra en ejecucion");
        return ESP_OK;
    }

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();

    logger_log(LOG_INFO, TAG, "Iniciando servidor en puerto %d...", config.server_port);
    
    if (httpd_start(&server, &config) == ESP_OK) {
        httpd_register_uri_handler(server, &root);
        httpd_register_uri_handler(server, &info);
        logger_log(LOG_INFO, TAG, "Servidor iniciado y rutas registradas");
        return ESP_OK;
    }
    
    logger_log(LOG_ERROR, TAG, "Fallo critico al iniciar HTTPD");
    return ESP_FAIL;
}

void stop_webserver(void)
{
    if (server) {
        httpd_stop(server);
        server = NULL;
        logger_log(LOG_INFO, TAG, "Servidor HTTP detenido");
    }
}