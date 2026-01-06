#include "esp_http_server.h"
#include "http_server.h"
#include "logs.h"

static httpd_handle_t server = NULL;

static esp_err_t root_get_handler(httpd_req_t *req)
{
    const char* resp_str = "<h1>Hola desde ESP32 SoftAP Server!</h1>"
                           "<p>El servidor HTTP esta funcionando.</p>";
    httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

static esp_err_t info_get_handler(httpd_req_t *req)
{
    const char* resp_str = "{\"device\":\"ESP32\",\"status\":\"online\",\"ap\":\"softap\"}";
    httpd_resp_set_type(req, "application/json");
    httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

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
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();

    logger_log(LOG_INFO, "Iniciando servidor en el puerto: '%d'", config.server_port);
    if (httpd_start(&server, &config) == ESP_OK) {
        logger_log(LOG_INFO, "Registrando URI handlers");
        httpd_register_uri_handler(server, &root);
        httpd_register_uri_handler(server, &info);
        return ESP_OK;
    }
    
    logger_log(LOG_ERROR, "Error al iniciar el servidor!.");
    return ESP_FAIL;
}