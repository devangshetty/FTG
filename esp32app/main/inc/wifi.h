/**
 * @file wifi.h
 * 
 * Control the WiFi of the board. It sets up a software Access Point which can
 * be used to connect to the board. The WiFi needs to be initialised before it
 * can be started. Currently there is no way to change the access point name or
 * the password.
 * 
 * TODO: add functions to change access point name and password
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
 * Initialise the WiFi into access point mode
 */
void wifi_init();

#endif
