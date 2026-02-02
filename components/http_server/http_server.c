/**
 * @file http_server.c
 * @brief Implementación de las rutas y lógica del servidor HTTP.
 */

#include "esp_http_server.h"
#include "logs.h"
#include "sd_card_manager.h"
#include <dirent.h>
#include <sys/stat.h>
#include <sys/time.h>

#include <cJSON.h>
#define STATE_TO_STR
#include "global_config.h"


static const char *TAG = "HTTP";
static httpd_handle_t server_handle = NULL;


// Proto para evitar que el editor se sobrecargue con un html muy pesado
//char* INDEX_HTML = "<html></html>";
#include "fallback_index.h" // Descomentar al momento de compilar

/** @brief Funcion helper para cumplir con CORS.
 * * No deberia haber problema en primer lugar si el ESP es un AP 
 * * más no está de más ponerlo.
 */
void set_cors_headers(httpd_req_t *req) {
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Headers", "Content-Type");
}

/**
 * @brief Inyecta el contexto en la URI y la registra en el servidor.
 */
static esp_err_t register_uri_with_ctx(httpd_handle_t server, httpd_uri_t *uri_struct, void *ctx) {
    if (server == NULL || uri_struct == NULL) return ESP_FAIL;

    uri_struct->user_ctx = ctx;

    return httpd_register_uri_handler(server, uri_struct);
}

/* ----- HANDLERS ----- */

/** @brief Handler para la pagina root */
static esp_err_t get_root_handler(httpd_req_t *req) {
    
    httpd_resp_set_type(req, "text/html");

    return httpd_resp_send(req, INDEX_HTML, HTTPD_RESP_USE_STRLEN);
}

/** @brief Handler para retornar el estado almacenado asi como
 * * Si actualmente la SD está disponible o no
 */
static esp_err_t get_status_handler(httpd_req_t *req) {
    device_context_t *ctx = (device_context_t *)req->user_ctx;

    if (ctx == NULL || ctx->state == NULL)
    {
        return ESP_FAIL;
    }
    set_cors_headers(req);
    logger_log(LOG_DEBUG, TAG, "Trigger de consulta ESTADO: %s", 
        state_to_str(ctx->state));
    
    time_t now;
    time(&now);
    cJSON *root = cJSON_CreateObject();

    cJSON_AddStringToObject(root, "status", state_to_str(ctx->state));
    cJSON_AddNumberToObject(root, "epoch", (double)now);
    cJSON_AddBoolToObject(root, "sd_present", ctx->config->sd_present);

    const char *sys_info = cJSON_PrintUnformatted(root);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_sendstr(req, sys_info);
    

    free((void *)sys_info);
    cJSON_Delete(root);
    return ESP_OK;
}

/** @brief Handler para retornar las configuraciones del sistema */
static esp_err_t get_config_handler(httpd_req_t *req) {
    device_context_t *ctx = (device_context_t *)req->user_ctx;

    if (ctx == NULL || ctx->state == NULL)
    {
        return ESP_FAIL;
    }
    
    set_cors_headers(req);
    logger_log(LOG_DEBUG, TAG, "Consultando Configuraciones: %s", 
        state_to_str(ctx->state));
    
    cJSON *root = cJSON_CreateObject();

    cJSON_AddNumberToObject(root, "pid_kp", ctx->config->pid_kp);
    cJSON_AddNumberToObject(root, "pid_ki", ctx->config->pid_ki);
    cJSON_AddNumberToObject(root, "pid_kd", ctx->config->pid_kd);
    cJSON_AddNumberToObject(root, "sampling_ms", ctx->config->sampling_ms);
    cJSON_AddNumberToObject(root, "total_samples", ctx->config->total_samples);

    const char *sys_info = cJSON_PrintUnformatted(root);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_sendstr(req, sys_info);

    free((void *)sys_info);
    cJSON_Delete(root);
    return ESP_OK;
}

/** @brief Handler para aplicar las condiguraciones del sistema */
static esp_err_t post_config_handler(httpd_req_t *req) {
    device_context_t *ctx = (device_context_t *)req->user_ctx;
    if (ctx == NULL || ctx->state == NULL)
    {
        return ESP_FAIL;
    }
    
    set_cors_headers(req);
    char content[512]; 
    size_t recv_size = (req->content_len < sizeof(content)) ? req->content_len : sizeof(content) - 1;

    int ret = httpd_req_recv(req, content, recv_size);
    if (ret <= 0) return ESP_FAIL;
    content[ret] = '\0';

    cJSON *root = cJSON_Parse(content);
    if (root == NULL) {
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "JSON Malformado");
        return ESP_FAIL;
    }

    cJSON *kp = cJSON_GetObjectItem(root, "pid_kp");
    if (cJSON_IsNumber(kp)) ctx->config->pid_kp = (float)kp->valuedouble;

    cJSON *ki = cJSON_GetObjectItem(root, "pid_ki");
    if (cJSON_IsNumber(ki)) ctx->config->pid_ki = (float)ki->valuedouble;

    cJSON *kd = cJSON_GetObjectItem(root, "pid_kd");
    if (cJSON_IsNumber(kd)) ctx->config->pid_kd = (float)kd->valuedouble;

    cJSON *smpl = cJSON_GetObjectItem(root, "sampling_ms");
    if (cJSON_IsNumber(smpl)) ctx->config->sampling_ms = (uint32_t)smpl->valueint;

    cJSON *total = cJSON_GetObjectItem(root, "total_samples");
    if (cJSON_IsNumber(total)) ctx->config->total_samples = (uint32_t)total->valueint;

    cJSON_Delete(root);

    logger_log(LOG_INFO, TAG, "Configuracion actualizada via Web");
    
    httpd_resp_set_type(req, "application/json");
    httpd_resp_sendstr(req, "{\"message\":\"Parametros actualizados\"}");

    return ESP_OK;
}

/** @brief Handler para el cambio de estado a CALIBRACION */
static esp_err_t get_calibrate_handler(httpd_req_t *req) {
    device_context_t *ctx = (device_context_t *)req->user_ctx;

    if (ctx == NULL || ctx->state == NULL)
    {
        return ESP_FAIL;
    }
    set_cors_headers(req);
    *(ctx->state) = STATE_CALIBRATION;

    logger_log(LOG_DEBUG, TAG, "Trigger a Calibracion. Nuevo estado: %s", 
        state_to_str(ctx->state));
    httpd_resp_sendstr(req, "Iniciando Calibracion...");
    
    return ESP_OK;
}

/** @brief Handler para desconectar el servidor y pasarlo a configs */
static esp_err_t get_standby_mode_set(httpd_req_t *req) {
    device_context_t *ctx = (device_context_t *)req->user_ctx;

    if (ctx == NULL || ctx->state == NULL)
    {
        return ESP_FAIL;
    }
    set_cors_headers(req);
    ctx->config->on_config = false;

    logger_log(LOG_DEBUG, TAG, "Se va a apagar la red. ");
    httpd_resp_sendstr(req, "Iniciando Calibracion...");
    
    return ESP_OK;
}

/** @brief descargar los csv segun la ruta */
static esp_err_t get_download_csv_handler(httpd_req_t *req) {
    char buf[128];
    char filename[64];
    char filepath[128];

    // 1. Obtener la Query String (lo que va después del ?)
    if (httpd_req_get_url_query_str(req, buf, sizeof(buf)) != ESP_OK) {
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Faltan parámetros en la URL");
        return ESP_FAIL;
    }

    // 2. Extraer el valor del argumento "name"
    if (httpd_query_key_value(buf, "name", filename, sizeof(filename)) != ESP_OK) {
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Parámetro 'name' no encontrado");
        return ESP_FAIL;
    }

    // 3. Construir la ruta completa y abrir el archivo
    snprintf(filepath, sizeof(filepath), "/sdcard/logs/%s", filename);
    FILE *f = fopen(filepath, "r");
    if (f == NULL) {
        logger_log(LOG_ERROR,TAG, "No se pudo abrir el archivo: %s", filepath);
        httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "Archivo no encontrado en SD");
        return ESP_FAIL;
    }

    httpd_resp_set_type(req, "text/csv");
    
    // Esta línea es la que le dice al navegador que NO abra el archivo, sino que lo guarde
    char header_val[128];
    snprintf(header_val, sizeof(header_val), "attachment; filename=\"%s\"", filename);
    httpd_resp_set_hdr(req, "Content-Disposition", header_val);

    // Streaming del archivo por trozos (Chunks)
    char *chunk_buffer = malloc(4096); // Buffer de 4KB
    size_t read_bytes;
    
    do {
        read_bytes = fread(chunk_buffer, 1, 4096, f);
        if (read_bytes > 0) {
            if (httpd_resp_send_chunk(req, chunk_buffer, read_bytes) != ESP_OK) {
                fclose(f);
                free(chunk_buffer);
                httpd_resp_sendstr_chunk(req, NULL); // Abortar envío
                return ESP_FAIL;
            }
        }
    } while (read_bytes > 0);

    // 6. Limpieza final
    free(chunk_buffer);
    fclose(f);
    httpd_resp_send_chunk(req, NULL, 0); // Indicar fin de transmisión
    return ESP_OK;
}

/** @brief envia un JSON con los archivos disponibles en /sdcard/logs/ */
static esp_err_t get_list_logs_json_handler(httpd_req_t *req) {
    char *path = "/sdcard/logs";
    struct dirent *entry;
    DIR *dir = opendir(path);

    if (!dir) {
        httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "SD no montada o directorio no encontrado");
        return ESP_FAIL;
    }

    // Creamos el objeto raíz JSON
    cJSON *root = cJSON_CreateObject();
    cJSON *files_array = cJSON_AddArrayToObject(root, "archivos");

    while ((entry = readdir(dir)) != NULL) {
        // Filtramos para no mostrar directorios ocultos o el actual/padre
        if (entry->d_name[0] == '.') continue;

        // Obtenemos información adicional como el tamaño
        struct stat entry_stat;
        char full_path[320];
        snprintf(full_path, sizeof(full_path), "%s/%s", path, entry->d_name);
        stat(full_path, &entry_stat);

        // Creamos un objeto para cada archivo
        cJSON *file_obj = cJSON_CreateObject();
        cJSON_AddStringToObject(file_obj, "nombre", entry->d_name);
        cJSON_AddNumberToObject(file_obj, "tamano_bytes", entry_stat.st_size);
        
        // Marcamos si es un directorio o un archivo
        cJSON_AddBoolToObject(file_obj, "es_directorio", S_ISDIR(entry_stat.st_mode));
        
        cJSON_AddItemToArray(files_array, file_obj);
    }
    closedir(dir);

    // Convertimos el JSON a string y lo enviamos
    const char *json_str = cJSON_PrintUnformatted(root);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_sendstr(req, json_str);

    // Limpieza de memoria
    free((void *)json_str);
    cJSON_Delete(root);

    return ESP_OK;
}

/** @brief Handler que recibe la hora en UNIX epoch para configurar el RTC
 * * del controlador
 */
static esp_err_t get_set_time_handler(httpd_req_t *req) {
    char buf[64];
    if (httpd_req_get_url_query_str(req, buf, sizeof(buf)) == ESP_OK) {
        char epoch_str[32];
        if (httpd_query_key_value(buf, "epoch", epoch_str, sizeof(epoch_str)) == ESP_OK) {
            
            time_t now = strtol(epoch_str, NULL, 10);
            struct timeval tv = { .tv_sec = now, .tv_usec = 0 };
            
            // Configura el RTC interno del ESP32
            settimeofday(&tv, NULL);
            
            logger_log(LOG_INFO, "TIME", "Hora actualizada por web: %ld", now);
            httpd_resp_sendstr(req, "Hora actualizada correctamente");
            return ESP_OK;
        }
    }
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Parámetro epoch faltante");
    return ESP_FAIL;
}


/* ----- DEFINICIÓN DE URIs ----- */

static httpd_uri_t get_uri_root = {
    .uri       = "/",
    .method    = HTTP_GET,
    .handler   = get_root_handler,
    .user_ctx  = NULL
};

static httpd_uri_t get_uri_status = {
    .uri = "/status",
    .method = HTTP_GET,
    .handler = get_status_handler,
    .user_ctx = NULL
};

static httpd_uri_t get_uri_config = {
    .uri = "/config",
    .method = HTTP_GET,
    .handler = get_config_handler,
    .user_ctx = NULL,
};

static httpd_uri_t post_uri_config = {
    .uri = "/config",
    .method = HTTP_POST,
    .handler = post_config_handler,
    .user_ctx = NULL,
};

static httpd_uri_t get_uri_calibration = {
    .uri = "/calibration",
    .method = HTTP_GET,
    .handler = get_calibrate_handler,
    .user_ctx = NULL
};

static httpd_uri_t get_uri_operation = {
    .uri = "/operation",
    .method = HTTP_GET,
    .handler = get_calibrate_handler,
    .user_ctx = NULL,
};

static httpd_uri_t get_uri_download_csv = {
    .uri="/download",
    .method = HTTP_GET,
    .handler = get_download_csv_handler,
    .user_ctx = NULL,
};

httpd_uri_t get_uri_list_logs = {
    .uri      = "/list",
    .method   = HTTP_GET,
    .handler  = get_list_logs_json_handler,
    .user_ctx = NULL
};

httpd_uri_t get_uri_set_time = {
    .uri      = "/set-time",
    .method   = HTTP_GET,
    .handler  = get_set_time_handler,
    .user_ctx = NULL
};

httpd_uri_t get_uri_set_standby = {
    .uri      = "/standby",
    .method   = HTTP_GET,
    .handler  = get_standby_mode_set,
    .user_ctx = NULL
};

/* ---- FUNCIONES PÚBLICAS ---- */

/** @brief La funcion inicia el servidor web */
esp_err_t start_webserver(device_context_t *device_ctx) {
    if (server_handle != NULL) {
        logger_log(LOG_INFO, TAG, "El server ya se encuentra corriendo");    
        return ESP_OK;
    }
    
    httpd_config_t config  = HTTPD_DEFAULT_CONFIG();
    config.max_uri_handlers = 12;
    config.stack_size = 8192; // Se aumenta el stack por seguridad.


    esp_err_t ret = httpd_start(&server_handle, &config);

    if (ret != ESP_OK) {
        logger_log(LOG_ERROR, TAG, "No se pudo iniciar el servidor. Error: %s", 
        esp_err_to_name(ret));
        return ESP_FAIL;
    }

    logger_log(LOG_INFO, TAG, "Iniciando el server en el puerto: '%d'", config.server_port);
    logger_log(LOG_DEBUG, TAG, "Registrando URI Handlers.");
    
    register_uri_with_ctx(server_handle, &get_uri_root,         device_ctx);
    register_uri_with_ctx(server_handle, &get_uri_status,       device_ctx);
    register_uri_with_ctx(server_handle, &get_uri_config,       device_ctx);
    register_uri_with_ctx(server_handle, &post_uri_config,      device_ctx);
    register_uri_with_ctx(server_handle, &get_uri_calibration,  device_ctx);
    register_uri_with_ctx(server_handle, &get_uri_operation,    device_ctx);
    register_uri_with_ctx(server_handle, &get_uri_download_csv, device_ctx);
    register_uri_with_ctx(server_handle, &get_uri_list_logs,    device_ctx);
    register_uri_with_ctx(server_handle, &get_uri_set_time,     device_ctx);
    register_uri_with_ctx(server_handle, &get_uri_set_standby,  device_ctx);
    
    return ESP_OK;
}

/** @brief la funcion detiene el servidor para liberar memoria */
esp_err_t stop_webserver() {
    if(server_handle) {
        logger_log(LOG_INFO, TAG, "Deteniendo servidor...");
        
        esp_err_t ret = httpd_stop(server_handle);
        
        if (ret!=ESP_OK) {    
            logger_log(LOG_ERROR, TAG, "Error no se pudo detener el servidor. Error: %s",
                esp_err_to_name(ret));    
            
            return ESP_FAIL;
        }

        server_handle = NULL;
        logger_log(LOG_INFO, TAG, "Servidor detenido con exito.");
        return ret;
    }

    logger_log(LOG_INFO, TAG, "El server ya estaba detenido.");  
    return ESP_OK;
}