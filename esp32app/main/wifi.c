#include "esp_event.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include <string.h>

#include "lwip/err.h"
#include "lwip/sys.h"


#include "wifi.h"

static const char *TAG = "WiFi softAP";

#define WIFI_NAMESPACE  "wifi"
#define WIFI_SSID_KEY   "ssid"
#define WIFI_PASS_KEY   "password"

/**
 * Handler for when clients connect and disconnect from the access point. Currently
 * just used for logging
 */
static void wifi_event_handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data) {
  if (event_id == WIFI_EVENT_AP_STACONNECTED) {
    /* client connected */
    wifi_event_ap_staconnected_t *event = (wifi_event_ap_staconnected_t *) event_data;
    ESP_LOGI(TAG, "station " MACSTR " join, AID=%d", MAC2STR(event->mac), event->aid);

  }
  else if (event_id == WIFI_EVENT_AP_STADISCONNECTED) {
    /* client disconnected */
    wifi_event_ap_stadisconnected_t *event = (wifi_event_ap_stadisconnected_t *) event_data;
    ESP_LOGI(TAG, "station " MACSTR " leave, AID=%d, reason=%d",
                    MAC2STR(event->mac), event->aid, event->reason);
  }
}


/* Function to save WiFi credentials to NVS */
esp_err_t wifi_save_credentials(const char *ssid, const char *password) {
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open(WIFI_NAMESPACE, NVS_READWRITE, &nvs_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Error opening NVS handle!");
        return err;
    }

    // Save SSID
    err = nvs_set_str(nvs_handle, WIFI_SSID_KEY, ssid);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Error saving SSID!");
        nvs_close(nvs_handle);
        return err;
    }

    // Save password
    err = nvs_set_str(nvs_handle, WIFI_PASS_KEY, password);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Error saving password!");
        nvs_close(nvs_handle);
        return err;
    }
    err = nvs_commit(nvs_handle);
    nvs_close(nvs_handle);

    if (err == ESP_OK) {
        ESP_LOGI(TAG, "WiFi credentials saved to NVS successfully.");
    }
    
    return err;
}


/* Function to load WiFi credentials from NVS */
esp_err_t wifi_load_credentials(char *ssid, size_t ssid_len, char *password, size_t pass_len) {
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open(WIFI_NAMESPACE, NVS_READONLY, &nvs_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Error opening NVS handle!: %s", esp_err_to_name(err));
        return err;
    }

    // Load SSID
    err = nvs_get_str(nvs_handle, WIFI_SSID_KEY, ssid, &ssid_len);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Error loading SSID!");
        nvs_close(nvs_handle);
        return err;
    }

    // Load password
    err = nvs_get_str(nvs_handle, WIFI_PASS_KEY, password, &pass_len);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Error loading password!");
        nvs_close(nvs_handle);
        return err;
    }

    nvs_close(nvs_handle);
    ESP_LOGI(TAG, "WiFi credentials loaded from NVS successfully.");
    return ESP_OK;
}


/**
 * Initialise the WiFi into access point mode
*/
void wifi_init() {
    // Load saved SSID and password from NVS
    char saved_ssid[32] = WIFI_DEFAULT_SSID;  // Default SSID
    char saved_password[64] = WIFI_DEFAULT_PASSWORD;  // Default password

    esp_err_t creds_loaded = wifi_load_credentials(saved_ssid, sizeof(saved_ssid), saved_password, sizeof(saved_password));

    if (creds_loaded != ESP_OK) {
        ESP_LOGI(TAG, "No saved WiFi credentials found, using defaults.");
    } else {
        ESP_LOGI(TAG, "Loaded saved WiFi credentials: SSID=%s", saved_ssid);
    }

    // Setup the network interface
    ESP_ERROR_CHECK( esp_netif_init() );
    ESP_ERROR_CHECK( esp_event_loop_create_default() );
    esp_netif_create_default_wifi_ap();

    // Configure the WiFi
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK( esp_wifi_init(&cfg) );

    // Register the callback for logging
    ESP_ERROR_CHECK( esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL, NULL) );

    // Setup the configuration for the access point with the loaded credentials
    wifi_config_t wifi_config = {
        .ap = {
            .ssid = "",
            .ssid_len = strlen(saved_ssid),
            .channel = WIFI_DEFAULT_CHANNEL,
            .password = "",
            .max_connection = WIFI_MAX_CLIENT_CONNECTIONS,
#ifdef CONFIG_ESP_WIFI_SOFTAP_SAE_SUPPORT
            .authmode = WIFI_AUTH_WPA3_PSK,
            .sae_pwe_h2e = WPA3_SAE_PWE_BOTH,
#else
            .authmode = WIFI_AUTH_WPA2_WPA3_PSK,
#endif
            .pmf_cfg = { .required = true },
        },
    };

    // Copy the loaded or default credentials into the WiFi config
    strncpy((char *)wifi_config.ap.ssid, saved_ssid, sizeof(wifi_config.ap.ssid));
    strncpy((char *)wifi_config.ap.password, saved_password, sizeof(wifi_config.ap.password));

    // If no password is set, open the AP without security
    if (strlen(saved_password) == 0) {
        wifi_config.ap.authmode = WIFI_AUTH_OPEN;
    }

    // Set country code for WiFi
    ESP_ERROR_CHECK(esp_wifi_set_country_code(WIFI_COUNTRY_CODE, true));

    // Put the WiFi in Access Point Mode
    ESP_ERROR_CHECK( esp_wifi_set_mode(WIFI_MODE_AP) );
    ESP_ERROR_CHECK( esp_wifi_set_config(WIFI_IF_AP, &wifi_config) );

    ESP_LOGI(TAG, "wifi_init_softap finished. SSID:%s password:%s channel:%d country:%s",
             saved_ssid, saved_password, WIFI_DEFAULT_CHANNEL, WIFI_COUNTRY_CODE);
}

void wifi_start() {
    ESP_ERROR_CHECK( esp_wifi_start() );
    ESP_LOGI(TAG, "Started WiFi Access Point");
}

void wifi_stop() {
    ESP_ERROR_CHECK(esp_wifi_stop());
    ESP_LOGI(TAG, "Stopped WiFi Access Point");
}

