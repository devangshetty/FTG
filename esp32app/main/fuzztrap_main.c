#include <esp_log.h>
#include <esp_system.h>
#include <nvs_flash.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "wifi.h"
#include "camera.h"
#include "filesystem.h"
#include "gpio.h"
#include "webserver.h"  

static const char *TAG = "main";

void app_main(void) {
  
  /* Initialize NVS */
  esp_err_t ret = nvs_flash_init();
  if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    ESP_ERROR_CHECK(nvs_flash_erase());
    ret = nvs_flash_init();
  }
  ESP_ERROR_CHECK(ret);

  /* Initialize the WiFi */
  ESP_LOGI(TAG, "Initializing WiFi");
  wifi_init();
  
  /* Load saved credentials from NVS and apply them */
  char ssid[32] = {0};
  char password[64] = {0};
  ret = wifi_load_credentials(ssid, sizeof(ssid), password, sizeof(password));  // Retrieve credentials
  if (ret == ESP_OK && strlen(ssid) > 0) {
    // If credentials are found and valid, apply them
    ESP_LOGI(TAG, "Applying saved WiFi credentials: SSID=%s", ssid);
    //wifi_apply_credentials(ssid, password);
  }

  /* Start the WiFi */
  ESP_LOGI(TAG, "Starting WiFi");
  wifi_start();

  /* Initialize the Camera */
  ESP_LOGI(TAG, "Initializing Camera");
  camera_init();

  /* Initialize the filesystem */
  ESP_ERROR_CHECK(filesystem_mount());

  /* Initialize the GPIO */
  ESP_LOGI(TAG, "Initializing GPIO");
  gpio_init();

  /* Start the Webserver */
  ESP_LOGI(TAG, "Starting Webserver");
  webserver_init();
  //webserver_start();

  while (true) {
    vTaskDelay(60000 / portTICK_PERIOD_MS);
  }
}
