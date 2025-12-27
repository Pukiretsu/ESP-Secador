#ifndef BENCHMARK_H
#define BENCHMARK_H

/**
 * @brief Inicializa el benchmark
 *        (Almacena los ticks)
 */
void start_benchmark(void);

/**
 * @brief FInaliza el benchmark
 *        (Almacena ticks y muestra el conteo final)
 */
void stop_benchmark(void);

#endif // BENCHMARK_H