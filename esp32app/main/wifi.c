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



/** The default SSID of the access point */
#define WIFI_DEFAULT_SSID "fuzztrap-gamma"

/** The default password */
#define WIFI_DEFAULT_PASSWORD "hLt2-Zr!9-8XFo-66bl-qebu-Mr1p-{hqn-LV41"

/** The default channel the WiFi will operate on */
#define WIFI_DEFAULT_CHANNEL 1

/** The maximum number of clients that can connect simultaneously */
#define WIFI_MAX_CLIENT_CONNECTIONS 4

/** The country code for the region the device will operate */
#define WIFI_COUNTRY_CODE "AU"

static const char *TAG = "WiFi softAP";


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


/**
 * Initialise the WiFi into access point mode
*/
void wifi_init() {

  /* setup the network interface */
  ESP_ERROR_CHECK( esp_netif_init() );
  ESP_ERROR_CHECK( esp_event_loop_create_default() );
  esp_netif_create_default_wifi_ap();

  /* configure the WiFi with the default config */
  wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
  ESP_ERROR_CHECK( esp_wifi_init(&cfg) );

  /* register the callback for logging */
  ESP_ERROR_CHECK( esp_event_handler_instance_register(
      WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL, NULL) );

  /* setup the configuration for the accesspoint */
  wifi_config_t wifi_config = {
    .ap = {
      .ssid = WIFI_DEFAULT_SSID,
      .ssid_len = strlen(WIFI_DEFAULT_SSID),
      .channel = WIFI_DEFAULT_CHANNEL,
      .password = WIFI_DEFAULT_PASSWORD,
      .max_connection = WIFI_MAX_CLIENT_CONNECTIONS,
#ifdef CONFIG_ESP_WIFI_SOFTAP_SAE_SUPPORT
      .authmode = WIFI_AUTH_WPA3_PSK,
      .sae_pwe_h2e = WPA3_SAE_PWE_BOTH,
#else /* CONFIG_ESP_WIFI_SOFTAP_SAE_SUPPORT */
      .authmode = WIFI_AUTH_WPA2_WPA3_PSK,
#endif
      .pmf_cfg = {
        .required = true,
      },
    },
  };

  ESP_ERROR_CHECK(esp_wifi_set_country_code(WIFI_COUNTRY_CODE, true));

  /* Put the WiFi in Access Point Mode */
  ESP_ERROR_CHECK( esp_wifi_set_mode(WIFI_MODE_AP) );
  ESP_ERROR_CHECK( esp_wifi_set_config(WIFI_IF_AP, &wifi_config) );

  ESP_LOGI(TAG, "wifi_init_softap finished. SSID:%s password:%s channel:%d country:%s",
           WIFI_DEFAULT_SSID,
           WIFI_DEFAULT_PASSWORD,
           WIFI_DEFAULT_CHANNEL,
           WIFI_COUNTRY_CODE
          );
}


/**
 * Start the WiFi Access Point
 */
void wifi_start() {
  ESP_ERROR_CHECK( esp_wifi_start() );
  ESP_LOGI(TAG, "Started WiFi Access Point");
}


/**
 * Stop the WiFi Access Point
 */
void wifi_stop() {
  ESP_ERROR_CHECK(esp_wifi_stop());
  ESP_LOGI(TAG, "Stopped WiFi Access Point");
}

