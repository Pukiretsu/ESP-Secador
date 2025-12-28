#include "benchmark.h"
#include "logs.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

TickType_t xStartTime;
TickType_t xEndTime;
TickType_t xElapsedTimeTicks;

const TickType_t xTickFrequencyMS = (1000 / configTICK_RATE_HZ);

// -- Public API --
void start_benchmark(void)
{
    xStartTime = xTaskGetTickCount();
    printf("\n");
    logger_log(LOG_DEBUG, "Benchmark Iniciado\n");
}

void stop_benchmark(void)
{
    xEndTime = xTaskGetTickCount();
    xElapsedTimeTicks = xEndTime - xStartTime;
    uint32_t tiempo_ms = xElapsedTimeTicks * xTickFrequencyMS;
    printf("\n");
    logger_log(LOG_DEBUG, "Benchmark Finalizado");
    logger_log(LOG_INFO, "Tiempo de ejecucion: %u ticks (~%u ms)\n", 
        (unsigned int)xElapsedTimeTicks,
        (unsigned int)tiempo_ms);
}