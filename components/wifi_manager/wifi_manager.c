/**
 * @file wifi_manager.c
 * @brief Implementación del punto de acceso (SoftAP) con soporte de logs.
 */

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_event.h"
#include "esp_wifi.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "nvs_flash.h"
#include "wifi_manager.h"
#include "logs.h"

/** @brief Configuraciones fijas de la red */
#define ESP_WIFI_CHANNEL           1
#define MAX_STA_CONN               4

static const char *TAG = "WIFI_MGR";
static esp_netif_t *s_ap_netif = NULL;

/**
 * @brief Manejador de eventos de Wi-Fi y IP.
 */
static void wifi_event_handler(void* arg, esp_event_base_t event_base,
                               int32_t event_id, void* event_data)
{
    if (event_id == WIFI_EVENT_AP_START) {
        logger_log(LOG_INFO, TAG, "Servidor SoftAP iniciado");
        
    } else if (event_id == WIFI_EVENT_AP_STACONNECTED) {
        wifi_event_ap_staconnected_t* event = (wifi_event_ap_staconnected_t*) event_data;
        logger_log(LOG_INFO, TAG, "Estación conectada - MAC: " MACSTR ", AID: %d", 
                   MAC2STR(event->mac), event->aid);
    
    } else if (event_id == WIFI_EVENT_AP_STADISCONNECTED) {
        wifi_event_ap_stadisconnected_t* event = (wifi_event_ap_stadisconnected_t*) event_data;
        logger_log(LOG_INFO, TAG, "Estación desconectada - MAC: " MACSTR ", AID: %d", 
                   MAC2STR(event->mac), event->aid);
    }
}

esp_err_t wifi_init_softap(const char* ssid, const char* password)
{
    // Inicialización ÚNICA del stack de red (solo si no se ha hecho antes)
    static bool is_netif_initialized = false;
    
    if (!is_netif_initialized) {
        esp_err_t ret = esp_netif_init();
        if (ret != ESP_OK) return ret;

        ret = esp_event_loop_create_default();
        // ESP_ERR_INVALID_STATE significa que el loop ya existe, lo cual es aceptable
        if (ret != ESP_OK && ret != ESP_ERR_INVALID_STATE) return ret;

        s_ap_netif = esp_netif_create_default_wifi_ap();
        is_netif_initialized = true;
    }

    // Esta parte sí debe ejecutarse cada vez que reiniciamos después de un esp_wifi_deinit()
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL));

    wifi_config_t wifi_config = {
        .ap = {
            .ssid_len = strlen(ssid),
            .channel = ESP_WIFI_CHANNEL,
            .max_connection = MAX_STA_CONN,
            .authmode = WIFI_AUTH_WPA_WPA2_PSK,
        },
    };

    memset(wifi_config.ap.ssid, 0, sizeof(wifi_config.ap.ssid));
    strncpy((char*)wifi_config.ap.ssid, ssid, sizeof(wifi_config.ap.ssid) - 1);

    if (password && strlen(password) >= 8) {
        memset(wifi_config.ap.password, 0, sizeof(wifi_config.ap.password));
        strncpy((char*)wifi_config.ap.password, password, sizeof(wifi_config.ap.password) - 1);
    } else {
        wifi_config.ap.authmode = WIFI_AUTH_OPEN;
        logger_log(LOG_WARNING, TAG, "Contraseña inválida o corta. Red configurada como ABIERTA.");
    }

    // 3. Configuración y Arranque de la Radio
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    logger_log(LOG_INFO, TAG, "SoftAP Iniciado. SSID: %s", ssid);

    return ESP_OK;
}

esp_err_t wifi_stop_softap(void) {
    // Detener la radio (esto pone el netif en estado 'down' automáticamente)
    esp_err_t err = esp_wifi_stop();
    if (err != ESP_OK) {
        logger_log(LOG_ERROR, TAG, "Error al detener Wi-Fi: %s", esp_err_to_name(err));
        return err;
    }

    // Des-inicializar el driver para liberar memoria de la radio
    err = esp_wifi_deinit();
    if (err != ESP_OK) {
        logger_log(LOG_ERROR, TAG, "Error al de-init Wi-Fi: %s", esp_err_to_name(err));
        return err;
    }

    // NO destruimos s_ap_netif ni el event loop.
    // Solo registramos que la radio ya no está activa.
    logger_log(LOG_INFO, TAG, "Radio Wi-Fi apagada, interfaz conservada.");
    return ESP_OK;
}