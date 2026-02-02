/**
 * @file logs.h
 * @brief Sistema de logging asíncrono para ESP32.
 * * Permite el registro de eventos con niveles de severidad, marcas de tiempo 
 * (Uptime o NTP) y soporte opcional para escritura en tarjeta SD.
 */

#ifndef LOGS_H
#define LOGS_H

#include <stdbool.h>
#include <string.h>
#include <stdarg.h>

/** @brief Longitud máxima del cuerpo del mensaje. */
#define LOGGER_MAX_MESSAGE_LENGTH 128
/** @brief Longitud máxima del tag identificador. */
#define LOGGER_MAX_TAG_LENGTH     16
/** @brief Cantidad de mensajes que pueden esperar en cola antes de ser descartados. */
#define LOGGER_QUEUE_LENGTH       15

/**
 * @brief Niveles de log disponibles.
 */
typedef enum {
    LOG_DEBUG,   /**< Depuración técnica. */
    LOG_INFO,    /**< Información operativa. */
    LOG_WARNING, /**< Advertencias (no críticas). */
    LOG_ERROR,   /**< Errores del sistema. */
    LOG_NONE     /**< Desactiva toda salida. */
} log_level_t;

/**
 * @brief Inicializa la cola y la tarea de sistema de logs.
 */
void logger_init(void);

/**
 * @brief Define el nivel de filtro global.
 * @param level Nivel mínimo a procesar.
 */
void logger_set_level(log_level_t level);

/**
 * @brief Configura la salida hacia la tarjeta SD.
 * @param enable True para activar la escritura en SD.
 * @param path Ruta del archivo de destino (ej: "/sdcard/sys.log").
 */
void logger_set_sd_enabled(bool enable, const char* path);

/**
 * @brief Bloquea la ejecución hasta que todos los mensajes en la cola se procesen.
 * * Esta función es crítica antes de realizar operaciones de desmontado de hardware 
 * (como apagar el bus SPI o desmontar la SD). Verifica cuántos mensajes quedan 
 * en la cola y espera a que la tarea consumidora los procese.
 * * @note Se recomienda llamar a logger_set_sd_enabled(false, NULL) justo antes 
 * de esta función para evitar que entren nuevos mensajes durante el vaciado.
 */
void logger_flush(void);

/**
 * @brief Envía un mensaje al sistema de logs.
 * @param level Nivel de severidad.
 * @param tag Etiqueta del módulo.
 * @param format Formato tipo printf.
 */
void logger_log(log_level_t level, const char *tag, const char *format, ...);

/**
 * @brief Registra una fila en el CSV de la fecha actual.
 * Uso: logger_csv_data("25.4; 60.2; 1013");
 */
void logger_csv_data(const char *format, ...);

/**
 * @brief Genera una ruta de archivo CSV basada en la fecha actual.
 * @param buffer Buffer donde se guardará la ruta.
 * @param size Tamaño del buffer.
 */
void logger_prepare_csv_file(char* buffer, size_t size);
#endif // LOGS_H