#ifndef GLOBAL_CONFIG_H
#define GLOBAL_CONFIG_H

/**
 * @brief Estados globales del sistema.
 */
typedef enum {
    STATE_WAITING_CONFIG, /**< Servidor web activo, esperando parámetros */
    STATE_CALIBRATION,    /**< Muestreo de caracterización sin control PID */
    STATE_OPERATION       /**< Ejecución activa con control PID y registro */
} system_state_t;

/**
 * @brief Parámetros de operación configurables via Web.
 */
typedef struct {
    float pid_kp;
    float pid_ki;
    float pid_kd;
    uint32_t sampling_ms;
    uint32_t total_samples;
    bool sd_present;
    bool on_config;
} config_params_t;


// Estructura para pasar por referencia al servidor
typedef struct {
    volatile system_state_t *state;
    config_params_t *config;
} device_context_t;

/**
 * @brief Obtiene la cadena representativa del estado.
 * * @return
 * char* String con el estado que representa. 
 */
char* state_to_str(volatile system_state_t* state);

#if defined(STATE_TO_STR)
char* state_to_str(volatile system_state_t *state) {
    switch (*state) {
        case STATE_WAITING_CONFIG: return "esperando_config";
        case STATE_CALIBRATION:    return "calibracion";
        case STATE_OPERATION:      return "operacion";
        default:                   return "desconocido";
    }
}
#endif // STATE_TO_STR

#endif // #GLOBAL_CONFIG_H