#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include "logs.h"
#include "esp_err.h"

/**
 * @brief Inicializa el sistema Wi-Fi y lo configura como SoftAP.
 *
 * @param ssid SSID de la red SoftAP.
 * @param password Contraseña de la red SoftAP (mínimo 8 caracteres, si está presente).
 * @return ESP_OK si la inicialización es exitosa, un código de error en caso contrario.
 */
esp_err_t wifi_init_softap(const char* ssid, const char* password);

/**
 * @brief Detiene el Wi-Fi, libera recursos (driver, NetIF, bucle de eventos)
 * para permitir una futura reactivación limpia.
 *
 * @return ESP_OK si la detención es exitosa, un código de error en caso contrario.
 */
esp_err_t wifi_stop_softap(void);

#endif // WIFI_MANAGER_H