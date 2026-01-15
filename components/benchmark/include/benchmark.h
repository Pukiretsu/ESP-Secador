/**
 * @file benchmark.h
 * @brief API para la medición de tiempos de ejecución en ESP32.
 * * Este módulo permite cronometrar intervalos de tiempo utilizando el contador
 * de ticks de FreeRTOS. Los resultados se reportan automáticamente a través
 * del sistema de logging configurado.
 * * @author Angel Gonzalez (Pukiretsu)
 * @date 2026
 */

#ifndef BENCHMARK_H
#define BENCHMARK_H

/**
 * @brief Inicia la captura de tiempo para el benchmark.
 * * Registra el valor actual de @c xTaskGetTickCount() en una variable interna.
 * Además, genera un evento de log con nivel @c LOG_DEBUG indicando el inicio
 * del proceso de medición.
 * * @note Esta función no es reentrante para el mismo proceso de medición; 
 * llamarla varias veces sobrescribirá el tiempo de inicio anterior.
 */
void start_benchmark(void);

/**
 * @brief Finaliza el benchmark y calcula los resultados.
 * * Calcula la diferencia de tiempo desde la última llamada a @ref start_benchmark.
 * Realiza la conversión de ticks a milisegundos y envía los resultados 
 * detallados al sistema de logs con niveles @c LOG_DEBUG y @c LOG_INFO.
 * * @note El cálculo de tiempo es preciso hasta la resolución del tick de 
 * FreeRTOS (típicamente 1ms o 10ms según la configuración del SDK).
 */
void stop_benchmark(void);

#endif // BENCHMARK_H