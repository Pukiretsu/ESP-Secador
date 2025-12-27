#include <stdio.h>
#include <stdarg.h>
#include "logs.h"
#include "freertos/task.h"

typedef struct
{
    log_level_t level;
    char message[LOGGER_MAX_MESSAGE_LENGTH];
} log_message_t;

static QueueHandle_t log_queue = NULL;

// --- PRIV FUNCTIONS ---

static const char* level_to_string(log_level_t level)
{
    switch (level) {
        case LOG_DEBUG:   return "DEBUG  ";
        case LOG_INFO:    return "INFO   ";
        case LOG_WARNING: return "WARNING";
        case LOG_ERROR:   return "ERROR  ";
        default:          return "UNKNOWN";
    }
}

static void logger_task(void *pvParameters)
{
    log_message_t msg;

    printf("\n--- Logger iniciado ---\n");

    while (1) {
        if (xQueueReceive(log_queue, &msg, portMAX_DELAY)) {
            printf("%s >> %s\n",
                   level_to_string(msg.level),
                   msg.message);
        }
    }
}

// --- PUBLIC API ---

void logger_init(void)
{
    if (log_queue != NULL) {
        return;
    }

    log_queue = xQueueCreate(LOGGER_QUEUE_LENGTH,
                             sizeof(log_message_t));

    xTaskCreate(
        logger_task,
        "logger_task",
        2048,
        NULL,
        5,
        NULL
    );
}

void logger_log(log_level_t level, const char *format, ...)
{
    if (log_queue == NULL) {
        return;
    }

    log_message_t msg;
    msg.level = level;

    va_list args;
    va_start(args, format);
    vsnprintf(msg.message,
              LOGGER_MAX_MESSAGE_LENGTH,
              format,
              args);
    va_end(args);

    xQueueSend(log_queue, &msg, 0);
}
