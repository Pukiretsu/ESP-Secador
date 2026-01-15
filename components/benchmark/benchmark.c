/**
 * @file benchmark.c
 * @brief Implementación de utilidades para la medición de tiempos de ejecución.
 * * Proporciona funciones para cronometrar bloques de código y reportar 
 * los resultados a través del sistema de logging asíncrono.
 */

#include "benchmark.h"
#include "logs.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/** * @brief Variable estática para almacenar el tiempo de inicio en ticks.
 */
static TickType_t xStartTime = 0;

/** * @brief Tag identificador para los mensajes de log de este módulo.
 */
static const char *TAG = "BENCHMARK";

/**
 * @brief Inicia el cronómetro del benchmark.
 * * Captura el tick actual de FreeRTOS y envía un mensaje de depuración al log.
 */
void start_benchmark(void)
{
    xStartTime = xTaskGetTickCount();
    logger_log(LOG_DEBUG, TAG, "Benchmark Iniciado");
}

/**
 * @brief Finaliza el cronómetro y reporta los resultados.
 * * Calcula la diferencia entre el tiempo actual y el de inicio, 
 * convirtiendo los ticks a milisegundos para una lectura humana.
 * Los resultados se envían con niveles DEBUG e INFO.
 */
void stop_benchmark(void)
{
    TickType_t xEndTime = xTaskGetTickCount();
    TickType_t xElapsedTimeTicks = xEndTime - xStartTime;
    
    // Convertir ticks a milisegundos usando la macro oficial de FreeRTOS
    uint32_t tiempo_ms = (uint32_t)pdTICKS_TO_MS(xElapsedTimeTicks);

    logger_log(LOG_DEBUG, TAG, "Benchmark Finalizado");
    
    logger_log(LOG_INFO, TAG, "Tiempo de ejecucion: %lu ticks (~%lu ms)", 
               (unsigned long)xElapsedTimeTicks,
               (unsigned long)tiempo_ms);
}