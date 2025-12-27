#ifndef LOGS_H
#define LOGS_H

#include <stdarg.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#define LOGGER_MAX_MESSAGE_LENGTH 128
#define LOGGER_QUEUE_LENGTH       10

typedef enum {
    LOG_DEBUG,
    LOG_INFO,
    LOG_WARNING,
    LOG_ERROR
} log_level_t;

/**
 * @brief Inicializa el sistema de logging
 *        (crea cola y tarea)
 */
void logger_init(void);

/**
 * @brief Envía un mensaje al logger
 */
void logger_log(log_level_t level, const char *format, ...);

#endif // LOGS_H