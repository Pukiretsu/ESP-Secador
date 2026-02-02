/**
 * @file logs.c
 * @brief Implementación de logs asíncronos con integración de sd_card_manager.h.
 */

#include "logs.h"
#include "sd_card_manager.h"
#include <stdio.h>
#include <time.h>
#include <sys/time.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

/**
 * @brief Paquete de datos que viaja por la cola.
 */
typedef struct {
    log_level_t level;
    int64_t timestamp;
    char tag[LOGGER_MAX_TAG_LENGTH];
    char message[LOGGER_MAX_MESSAGE_LENGTH];
} log_message_t;

static QueueHandle_t log_queue = NULL;
static log_level_t min_log_level = LOG_DEBUG;
static bool sd_enabled = false;
static char sd_file_path[64] = {0};

/**
 * @brief Obtiene la cadena representativa del nivel.
 */
static const char* level_to_str(log_level_t level) {
    switch (level) {
        case LOG_DEBUG:   return "D";
        case LOG_INFO:    return "I";
        case LOG_WARNING: return "W";
        case LOG_ERROR:   return "E";
        default:          return "U";
    }
}

/**
 * @brief Tarea consumidora de logs.
 */
static void logger_task(void *pvParameters) {
    log_message_t msg;
    char time_buf[32];
    char full_line[LOGGER_MAX_MESSAGE_LENGTH + 90];

    while (1) {
        if (xQueueReceive(log_queue, &msg, portMAX_DELAY)) {
            // Dentro del case "CSV_DATA" en logger_task:
            if (strcmp(msg.tag, "CSV_DATA") == 0) {
                if (sd_enabled && sd_manager_is_ready()) {
                    char csv_path[128];
                    // 1. Aseguramos que el archivo exista y tenga cabecera
                    logger_prepare_csv_file(csv_path, sizeof(csv_path));
                    
                    // 2. Formateamos la línea con el tiempo
                    char csv_line[LOGGER_MAX_MESSAGE_LENGTH + 32];
                    time_t now = msg.timestamp / 1000000;
                    struct tm ti;
                    localtime_r(&now, &ti);
                    
                    // Agregamos el timestamp al inicio de la ráfaga de datos
                    snprintf(csv_line, sizeof(csv_line), "%02d:%02d:%02d;%s\n", 
                            ti.tm_hour, ti.tm_min, ti.tm_sec, msg.message);

                    // 3. Escribimos (Append)
                    sd_manager_append_file(csv_path, csv_line);
                }
                continue;
            }
            
            time_t now = msg.timestamp / 1000000;
            struct tm timeinfo;
            localtime_r(&now, &timeinfo);
            uint32_t ms = (msg.timestamp / 1000) % 1000;

            // Selección de formato de tiempo (NTP vs Uptime)
            if (timeinfo.tm_year > (2020 - 1900)) {
                strftime(time_buf, sizeof(time_buf), "%Y-%m-%d %H:%M:%S", &timeinfo);
                snprintf(full_line, sizeof(full_line), "[%s.%03lu] [%s] %s: %s\n", 
                         time_buf, ms, level_to_str(msg.level), msg.tag, msg.message);
            } else {
                float uptime = msg.timestamp / 1000000.0;
                snprintf(full_line, sizeof(full_line), "[%10.3f] [%s] %s: %s\n", 
                         uptime, level_to_str(msg.level), msg.tag, msg.message);
            }

            // Salida a Consola
            printf("%s", full_line);

            // Salida a SD usando API externa
            if (sd_enabled && sd_manager_is_ready() && strcmp(msg.tag, "SD_CARD") != 0) {
                esp_err_t err = sd_manager_append_file(sd_file_path, full_line);
                
                if (err != ESP_OK) {
                    printf(">>> [LOGGER_ERROR] No se pudo escribir en SD, Desactivando... Error: %s | Tag: %s\n", 
                           esp_err_to_name(err), msg.tag);
                    
                    if (err == ESP_ERR_NOT_FOUND) {
                        printf(">>> [LOGGER_WARNING] Ruta no encontrada. Registro en SD desactivado.\n");
                    }
                    sd_enabled = false;
                }
            }
        }
    }
}

void logger_init(void) {
    if (log_queue != NULL) return;
    log_queue = xQueueCreate(LOGGER_QUEUE_LENGTH, sizeof(log_message_t));
    xTaskCreate(logger_task, "logger_task", 4096, NULL, 5, NULL);
}

void logger_set_level(log_level_t level) {
    min_log_level = level;
}

void logger_set_sd_enabled(bool enable, const char* path) {
    sd_enabled = enable;
    if (path) strncpy(sd_file_path, path, sizeof(sd_file_path)-1);
}

/**
 * @brief Espera activa para el vaciado de la cola de logs.
 * * Utiliza @c uxQueueMessagesWaiting para monitorear el estado de la cola y 
 * @c vTaskDelay para ceder tiempo de CPU a la tarea @c logger_task. 
 * Incluye un margen de seguridad final para garantizar que las operaciones 
 * de entrada/salida (I/O) en el sistema de archivos hayan concluido.
 */
void logger_flush(void) {
    if (log_queue == NULL) {
        return;
    }

    // Monitoreo de la cola
    while (uxQueueMessagesWaiting(log_queue) > 0) {
        // Ceder el paso a la tarea consumidora (prioridad 5)
        vTaskDelay(pdMS_TO_TICKS(10)); 
    }

    /* * Margen de seguridad: 
     * Aunque la cola esté vacía, la última operación de escritura en FatFS 
     * podría estar en los buffers de escritura del driver SPI.
     */
    vTaskDelay(pdMS_TO_TICKS(100));
}

void logger_log(log_level_t level, const char *tag, const char *format, ...) {
    if (!log_queue || level < min_log_level) return;

    log_message_t msg;
    msg.level = level;

    struct timeval tv;
    gettimeofday(&tv, NULL);
    msg.timestamp = (int64_t)tv.tv_sec * 1000000L + tv.tv_usec;
    
    snprintf(msg.tag, sizeof(msg.tag), "%s", tag);

    va_list args;
    va_start(args, format);
    vsnprintf(msg.message, sizeof(msg.message), format, args);
    va_end(args);

    // Envío no bloqueante
    xQueueSend(log_queue, &msg, 0);
}


void logger_csv_data(const char *format, ...) {
    if (!log_queue) return;

    log_message_t msg;
    msg.level = LOG_INFO; // Nivel info por defecto
    
    struct timeval tv;
    gettimeofday(&tv, NULL);
    msg.timestamp = (int64_t)tv.tv_sec * 1000000L + tv.tv_usec;
    
    // Usamos este TAG especial para que la tarea logger sepa qué hacer
    snprintf(msg.tag, sizeof(msg.tag), "CSV_DATA");

    va_list args;
    va_start(args, format);
    vsnprintf(msg.message, sizeof(msg.message), format, args);
    va_end(args);

    xQueueSend(log_queue, &msg, 0);
}

/**
 * @brief Obtiene la ruta y asegura que el archivo exista con su cabecera
 */
void logger_prepare_csv_file(char* path_buf, size_t size) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    struct tm ti;
    localtime_r(&tv.tv_sec, &ti);

    // Si el año es 1970, el reloj no está sincronizado
    if (ti.tm_year < (2020 - 1900)) {
        snprintf(path_buf, size, "/sdcard/logs/offline.csv");
    } else {
        // Formato ISO: YYYY-MM-DD.csv (Usa guiones, es más estándar)
        snprintf(path_buf, size, "/sdcard/logs/%04d-%02d-%02d.csv", 
                 ti.tm_year + 1900, ti.tm_mon + 1, ti.tm_mday);
    }
    printf(">>> ruta: %s\n", path_buf);
    
    FILE* f = fopen(path_buf, "r");
    if (f == NULL) {
        esp_err_t ret = sd_manager_write_file(path_buf,"TIME;Plenum_T;B1_T;B1_H;B2_T;B2_H;B3_T;B3_H;B4_T;B4_H;Colector_T;Colector_H\n");
        if (ret != ESP_OK) {
            printf("ALGUNA ESTUPIDEZ FALLO...\n");
        } else {
            printf("Se logro crear el archivo con exito ruta: %s\n", path_buf);
        }
    } else {
        printf("ruta: %s ya creada simplemente escribiendo.\n", path_buf);
    }
}