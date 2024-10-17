/**
 * @file wifi.h
 * 
 * Control the WiFi of the board. It sets up a software Access Point which can
 * be used to connect to the board. The WiFi needs to be initialised before it
 * can be started. The SSID and password can be changed and saved to NVS.
 */

#ifndef _FUZZTRAP_WIFI
#define _FUZZTRAP_WIFI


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

/**
 * Stop the WiFi Access Point
 */
void wifi_stop();

/**
 * Start the WiFi Access Point
 */
void wifi_start();

/**
 * Initialise the WiFi into access point mode. This function also attempts to
 * load previously saved SSID and password from NVS. If no saved credentials 
 * are found, it falls back to the default SSID and password.
 */
void wifi_init();

/**
 * Save the provided SSID and password into NVS.
 * 
 * @param ssid The SSID of the WiFi access point
 * @param password The password of the WiFi access point
 * 
 * @return ESP_OK if the credentials were saved successfully, otherwise an error code.
 */
esp_err_t wifi_save_credentials(const char *ssid, const char *password);

/**
 * Load the WiFi SSID and password from NVS.
 * 
 * @param ssid A buffer to store the loaded SSID
 * @param ssid_len The size of the SSID buffer
 * @param password A buffer to store the loaded password
 * @param pass_len The size of the password buffer
 * 
 * @return ESP_OK if the credentials were loaded successfully, otherwise an error code.
 */
esp_err_t wifi_load_credentials(char *ssid, size_t ssid_len, char *password, size_t pass_len);

#endif 
