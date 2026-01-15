/**
 * @file wifi_manager.h
 * @brief API para la gestión del modo Punto de Acceso (SoftAP) en ESP32.
 * * Este módulo encapsula la complejidad de la pila TCP/IP (LwIP) y el driver 
 * de Wi-Fi de ESP-IDF, permitiendo levantar una red inalámbrica local de forma rápida.
 */

#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include "esp_err.h"
#include "logs.h"

/**
 * @brief Inicializa el stack de red y configura el Wi-Fi en modo SoftAP.
 * * La función realiza las siguientes operaciones:
 * 1. Inicializa la interfaz de red (NetIF).
 * 2. Crea el bucle de eventos del sistema.
 * 3. Configura el SSID y la seguridad (WPA2-PSK o Abierta).
 * 4. Inicia el driver de Wi-Fi.
 * * @param ssid Cadena de caracteres con el nombre de la red (SSID).
 * @param password Cadena de caracteres con la clave. Debe tener al menos 8 
 * caracteres para seguridad WPA2. Si es menor o NULL, 
 * la red se crea sin contraseña (Open).
 * * @note Requiere que @c nvs_flash_init() haya sido llamado previamente.
 * * @return 
 * - ESP_OK: La red se inició correctamente.
 * - ESP_ERR_WIFI_SSID: SSID inválido.
 * - Otros códigos de error provenientes del stack de Wi-Fi de ESP-IDF.
 */
esp_err_t wifi_init_softap(const char* ssid, const char* password);

/**
 * @brief Detiene el servicio Wi-Fi y libera los recursos del sistema.
 * * Realiza un apagado ordenado:
 * 1. Detiene el driver Wi-Fi y lo desinicializa.
 * 2. Destruye la interfaz de red (NetIF) para liberar memoria del heap.
 * 3. Elimina el bucle de eventos del sistema.
 * * Esta función es esencial para permitir una reactivación limpia del Wi-Fi 
 * sin dejar residuos de memoria o manejadores abiertos.
 * * @return 
 * - ESP_OK: El sistema se detuvo y los recursos fueron liberados.
 * - Otros códigos de error si algún servicio no pudo cerrarse correctamente.
 */
esp_err_t wifi_stop_softap(void);

#endif // WIFI_MANAGER_H