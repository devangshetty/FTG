#include <esp_log.h>
#include <esp_system.h>
#include <nvs_flash.h>
#include <string.h>
#include <sys/param.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "wifi.h"
#include "camera.h"
#include "filesystem.h"
#include "gpio.h"
#include "esp_http_server.h"

static const char *TAG = "main";

/* HTML content to be served */
static const char *HTML_PAGE =
"<!DOCTYPE html>"
"<html lang=\"en\">"
"<head>"
"    <meta charset=\"UTF-8\">"
"    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">"
"    <title>FuzzTrapGamma - Camera Control</title>"
"    <style>"
"        body {"
"            font-family: 'Arial', sans-serif;"
"            background-color: #f0f0f0;"
"            margin: 0;"
"            padding: 0;"
"            display: flex;"
"            flex-direction: column;"
"            justify-content: center;"
"            align-items: center;"
"            height: 100vh;"
"        }"
"        header {"
"            background-color: #007BFF;"
"            color: white;"
"            padding: 20px;"
"            width: 100%;"
"            text-align: center;"
"        }"
"        h1 {"
"            margin: 0;"
"            font-size: 2.5rem;"
"        }"
"        .container {"
"            background-color: #ffffff;"
"            border-radius: 10px;"
"            box-shadow: 0 4px 8px rgba(0, 0, 0, 0.1);"
"            padding: 20px;"
"            max-width: 800px;"
"            text-align: center;"
"        }"
"        img {"
"            width: 100%;"
"            height: auto;"
"            border-radius: 10px;"
"            margin: 20px 0;"
"        }"
"        .buttons {"
"            margin-top: 20px;"
"        }"
"        .btn {"
"            padding: 12px 24px;"
"            margin: 10px;"
"            font-size: 1rem;"
"            color: white;"
"            background-color: #28a745;"
"            border: none;"
"            border-radius: 5px;"
"            cursor: pointer;"
"            transition: background-color 0.3s;"
"        }"
"        .btn:hover {"
"            background-color: #218838;"
"        }"
"        .btn-secondary {"
"            background-color: #007BFF;"
"        }"
"        .btn-secondary:hover {"
"            background-color: #0056b3;"
"        }"
"        footer {"
"            background-color: #333;"
"            color: white;"
"            padding: 10px;"
"            position: fixed;"
"            bottom: 0;"
"            width: 100%;"
"            text-align: center;"
"        }"
"        @media (max-width: 600px) {"
"            h1 { font-size: 2rem; }"
"            .container { padding: 15px; }"
"            .btn { padding: 10px 20px; font-size: 0.9rem; }"
"        }"
"    </style>"
"</head>"
"<body>"
"    <header><h1>FuzzTrapGamma - Camera Control</h1></header>"
"    <div class=\"container\">"
"        <h2>Live Camera Feed</h2>"
"        <img src=\"/camera.jpg\" alt=\"Camera Image\" id=\"cameraImage\">"
"        <div class=\"buttons\">"
"            <button class=\"btn btn-secondary\" onclick=\"refreshImage()\">Refresh Image</button>"
"            <button class=\"btn\" onclick=\"toggleCamera()\">Toggle Camera</button>"
"        </div>"
"    </div>"
"    <footer>&copy; 2024 FuzzTrapGamma</footer>"
"    <script>"
"        function refreshImage() {"
"            document.getElementById('cameraImage').src = '/camera.jpg?t=' + new Date().getTime();"
"        }"
"        function toggleCamera() {"
"            alert('Camera toggled!');"
"        }"
"    </script>"
"</body>"
"</html>";


/* HTTP GET handler for the HTML page */
esp_err_t html_get_handler(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, HTML_PAGE, strlen(HTML_PAGE));
    return ESP_OK;
}

/* HTTP GET handler for capturing and returning a camera image */
esp_err_t capture_get_handler(httpd_req_t *req)
{
    ESP_LOGI(TAG, "Capturing image");
    
    camera_fb_t *pic = esp_camera_fb_get();  // Capture the image
    if (!pic) {
        ESP_LOGE(TAG, "Camera capture failed");
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    // Send the image back in the HTTP response
    httpd_resp_set_type(req, "image/jpeg");
    httpd_resp_set_hdr(req, "Content-Disposition", "inline; filename=capture.jpg");
    httpd_resp_send(req, (const char *)pic->buf, pic->len);

    // Return the frame buffer back 
    esp_camera_fb_return(pic);
    return ESP_OK;
}

/* URI handler for the HTML page */
httpd_uri_t html = {
    .uri      = "/",
    .method   = HTTP_GET,
    .handler  = html_get_handler,
    .user_ctx = NULL
};

/* URI handler for capturing an image */
httpd_uri_t capture = {
    .uri      = "/camera.jpg",
    .method   = HTTP_GET,
    .handler  = capture_get_handler,
    .user_ctx = NULL
};

httpd_handle_t start_webserver(void)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    httpd_handle_t server = NULL;

    if (httpd_start(&server, &config) == ESP_OK) {
        httpd_register_uri_handler(server, &html);   // Register the HTML handler
        httpd_register_uri_handler(server, &capture);  // Register the capture URI handler
    }
    return server;
}

void app_main(void) {
  
  /* Initialize NVS */
  esp_err_t ret = nvs_flash_init();
  if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    ESP_ERROR_CHECK(nvs_flash_erase());
    ret = nvs_flash_init();
  }
  ESP_ERROR_CHECK(ret);

  /* Initialise the WiFi */
  ESP_LOGI(TAG, "Initializing WiFi");
  wifi_init();

  /* Start the WiFi */
  ESP_LOGI(TAG, "Starting WiFi");
  wifi_start();

  /* Initialise the camera */
  ESP_LOGI(TAG, "Initializing Camera");
  camera_init();

  /* Initialize the filesystem */
  ESP_ERROR_CHECK(filesystem_mount());

  /* Initialize the GPIO */
  ESP_LOGI(TAG, "Initializing GPIO");
  gpio_init();

  /* Start the HTTP server */
  ESP_LOGI(TAG, "Starting HTTP Server");
  start_webserver();

  while (true) {
    vTaskDelay(60000 / portTICK_PERIOD_MS);
  }
}
