/**
 * @file logs.c
 * @brief Implementación de logs asíncronos con integración de sd_card_manager.h.
 */

#include "logs.h"
#include "sd_card_manager.h"
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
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
        case LOG_DEBUG:   return "DEBUG";
        case LOG_INFO:    return "INFO";
        case LOG_WARNING: return "WARN";
        case LOG_ERROR:   return "ERROR";
        default:          return "UNKN";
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
            time_t now = msg.timestamp / 1000000;
            struct tm timeinfo;
            localtime_r(&now, &timeinfo);
            uint32_t ms = (msg.timestamp / 1000) % 1000;

            // Selección de formato de tiempo (NTP vs Uptime)
            if (timeinfo.tm_year > (2020 - 1900)) {
                strftime(time_buf, sizeof(time_buf), "%Y-%m-%d %H:%M:%S", &timeinfo);
                snprintf(full_line, sizeof(full_line), "[%s.%03d] [%s] %s: %s\n", 
                         time_buf, ms, level_to_str(msg.level), msg.tag, msg.message);
            } else {
                float uptime = msg.timestamp / 1000000.0;
                snprintf(full_line, sizeof(full_line), "[%10.3f] [%s] %s: %s\n", 
                         uptime, level_to_str(msg.level), msg.tag, msg.message);
            }

            // Salida a Consola
            printf("%s", full_line);

            // Salida a SD usando API externa
            if (sd_enabled && sd_file_path[0] != '\0') {
                sd_manager_append_file(sd_file_path, full_line);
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