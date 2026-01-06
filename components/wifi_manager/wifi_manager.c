#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"

#include "esp_system.h"
#include "esp_event.h"

#include "esp_wifi.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "nvs_flash.h"

#include "wifi_manager.h"

#define ESP_WIFI_CHANNEL           1
#define MAX_STA_CONN               4

static esp_netif_t *s_ap_netif = NULL;

static void wifi_event_handler(void* arg, esp_event_base_t event_base,
                               int32_t event_id, void* event_data)
{
    if (event_id == WIFI_EVENT_AP_START) {
        logger_log(LOG_INFO, "WIFI: SOFTAP Iniciado");
        
    } else if (event_id == WIFI_EVENT_AP_STACONNECTED) {
        wifi_event_ap_staconnected_t* event = (wifi_event_ap_staconnected_t*) event_data;
        logger_log(LOG_INFO, "WIFI: estación: %d conectada, AID=%d", 
            MAC2STR(event->mac), event->aid);
    
    } else if (event_id == WIFI_EVENT_AP_STADISCONNECTED) {
        wifi_event_ap_stadisconnected_t* event = (wifi_event_ap_stadisconnected_t*) event_data;
        logger_log(LOG_INFO, "WIFI: estación: %d desconectada, AID=%d", 
            MAC2STR(event->mac), event->aid);

    }
}

esp_err_t wifi_init_softap(const char* ssid, const char* password)
{
    ESP_ERROR_CHECK(esp_netif_init());

    ESP_ERROR_CHECK(esp_event_loop_create_default());

    s_ap_netif = esp_netif_create_default_wifi_ap();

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

    strncpy((char*)wifi_config.ap.ssid, ssid, sizeof(wifi_config.ap.ssid) - 1);
    if (password && strlen(password) >= 8) {
        strncpy((char*)wifi_config.ap.password, password, sizeof(wifi_config.ap.password) - 1);
    } else {
        wifi_config.ap.authmode = WIFI_AUTH_OPEN;
        logger_log(LOG_WARNING, "WIFI: Contraseña muy corta, usando una red abierta.");
    }

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wifi_config));

    ESP_ERROR_CHECK(esp_wifi_start());

    logger_log(LOG_INFO, "WIFI: Red iniciada. SSID:%s channel:%d",
             ssid, ESP_WIFI_CHANNEL);

    return ESP_OK;
}

esp_err_t wifi_stop_softap(void)
{
    logger_log(LOG_INFO, "Deteniendo SoftAP y liberando recursos...");
    esp_err_t err;

    err = esp_wifi_stop();
    if (err != ESP_OK && err != ESP_ERR_WIFI_NOT_INIT) {
        logger_log(LOG_ERROR, "Error al detener Wi-Fi: %s", esp_err_to_name(err));
        return err;
    }

    err = esp_wifi_deinit();
    if (err != ESP_OK && err != ESP_ERR_WIFI_NOT_INIT) {
        logger_log(LOG_ERROR, "Error al detener Wi-Fi: %s", esp_err_to_name(err));
        return err;
    }

    if (s_ap_netif) {
        esp_netif_destroy(s_ap_netif);
        s_ap_netif = NULL;
        logger_log(LOG_INFO, "NetIF de SoftAP destruida.");
    }

    err = esp_event_loop_delete_default();
    if (err != ESP_OK) {
        logger_log(LOG_WARNING, "Error al borrar bucle de eventos (no fatal): %s", esp_err_to_name(err));
    }

    logger_log(LOG_INFO, "SoftAP detenido y recursos liberados.");

    return ESP_OK;
}