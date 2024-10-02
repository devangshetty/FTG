#include "esp_log.h"
#include "esp_http_server.h"
#include "webserver.h"
#include "camera.h"

static const char *TAG = "webserver";
httpd_handle_t server = NULL;

/* HTML code to be served */
static const char* index_html = "<!DOCTYPE html>"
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
"        .input-section {"
"            margin-top: 20px;"
"        }"
"        .input-section label {"
"            font-size: 1.2rem;"
"            margin-right: 10px;"
"        }"
"        .input-section input {"
"            padding: 10px;"
"            font-size: 1rem;"
"            border-radius: 5px;"
"            border: 1px solid #ccc;"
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
"        <div class=\"input-section\">"
"            <h3>WiFi On/Off Times</h3>"
"            <label for=\"wifi-on\">WiFi On:</label>"
"            <input type=\"time\" id=\"wifi-on\" />"
"            <label for=\"wifi-off\">WiFi Off:</label>"
"            <input type=\"time\" id=\"wifi-off\" />"
"            <button class=\"btn btn-secondary\" onclick=\"setWifiTimes()\">Set WiFi Times</button>"
"        </div>"
"        <div class=\"input-section\">"
"            <h3>Armed On/Off Times</h3>"
"            <label for=\"armed-on\">Armed On:</label>"
"            <input type=\"time\" id=\"armed-on\" />"
"            <label for=\"armed-off\">Armed Off:</label>"
"            <input type=\"time\" id=\"armed-off\" />"
"            <button class=\"btn btn-secondary\" onclick=\"setArmedTimes()\">Set Armed Times</button>"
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
"        function setWifiTimes() {"
"            let wifiOn = document.getElementById('wifi-on').value;"
"            let wifiOff = document.getElementById('wifi-off').value;"
"            fetch('/wifi-time-set', {"
"                method: 'POST',"
"                headers: { 'Content-Type': 'application/json' },"
"                body: JSON.stringify({ wifi_on: wifiOn, wifi_off: wifiOff })"
"            }).then(response => response.text()).then(data => alert(data));"
"        }"
"        function setArmedTimes() {"
"            let armedOn = document.getElementById('armed-on').value;"
"            let armedOff = document.getElementById('armed-off').value;"
"            fetch('/armed-time-set', {"
"                method: 'POST',"
"                headers: { 'Content-Type': 'application/json' },"
"                body: JSON.stringify({ armed_on: armedOn, armed_off: armedOff })"
"            }).then(response => response.text()).then(data => alert(data));"
"        }"
"    </script>"
"</body>"
"</html>";


/* HTTP GET handler for serving the HTML page */
esp_err_t index_get_handler(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, index_html, strlen(index_html));
    return ESP_OK;
}

/* HTTP GET handler for capturing and returning a camera image */
esp_err_t capture_get_handler(httpd_req_t *req) {
    ESP_LOGI(TAG, "Capturing image");

    // Use the camera_capture function instead of direct access
    esp_err_t ret = camera_capture();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to capture image");
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    // Respond with success if the image was captured and stored successfully
    const char* resp_str = "Image captured and stored successfully!";
    httpd_resp_send(req, resp_str, strlen(resp_str));
    return ESP_OK;
}

/* WiFi Time Set POST handler */
esp_err_t wifi_time_set_post_handler(httpd_req_t *req) {
    char content[100];
    int ret = httpd_req_recv(req, content, req->content_len);
    if (ret <= 0) {
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    // Extract the WiFi on and off times from the JSON content
    cJSON *root = cJSON_Parse(content);
    const char *wifi_on_str = cJSON_GetObjectItem(root, "wifi_on")->valuestring;
    const char *wifi_off_str = cJSON_GetObjectItem(root, "wifi_off")->valuestring;

    // Convert to struct tm and call rtc_set_wifi_on_time and rtc_set_wifi_off_time
    struct tm wifi_on_time = {0};
    struct tm wifi_off_time = {0};
    strptime(wifi_on_str, "%H:%M", &wifi_on_time);
    strptime(wifi_off_str, "%H:%M", &wifi_off_time);

    rtc_set_wifi_on_time(&wifi_on_time);
    rtc_set_wifi_off_time(&wifi_off_time);

    cJSON_Delete(root);

    httpd_resp_sendstr(req, "WiFi times set successfully");

    return ESP_OK;
}

/* Armed Time Set POST handler */
esp_err_t armed_time_set_post_handler(httpd_req_t *req) {
    char content[100];
    int ret = httpd_req_recv(req, content, req->content_len);
    if (ret <= 0) {
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    // Extract the Armed on and off times from the JSON content
    cJSON *root = cJSON_Parse(content);
    const char *armed_on_str = cJSON_GetObjectItem(root, "armed_on")->valuestring;
    const char *armed_off_str = cJSON_GetObjectItem(root, "armed_off")->valuestring;

    // Convert to struct tm and call rtc_set_armed_on_time and rtc_set_armed_off_time
    struct tm armed_on_time = {0};
    struct tm armed_off_time = {0};
    strptime(armed_on_str, "%H:%M", &armed_on_time);
    strptime(armed_off_str, "%H:%M", &armed_off_time);

    rtc_set_armed_on_time(&armed_on_time);
    rtc_set_armed_off_time(&armed_off_time);

    cJSON_Delete(root);

    httpd_resp_sendstr(req, "Armed times set successfully");
    return ESP_OK;
}


/* URI handler for serving the HTML page */
httpd_uri_t index_page = {
    .uri      = "/",
    .method   = HTTP_GET,
    .handler  = index_get_handler,
    .user_ctx = NULL
};

/* URI handler for capturing an image */
httpd_uri_t capture = {
    .uri      = "/capture",
    .method   = HTTP_GET,
    .handler  = capture_get_handler,
    .user_ctx = NULL
};

/* URI handler for setting WiFi time */
httpd_uri_t wifi_time_set = {
    .uri      = "/wifi-time-set",
    .method   = HTTP_POST,
    .handler  = set_wifi_time_post_handler,
    .user_ctx = NULL
};

/* URI handler for setting Armed time */
httpd_uri_t armed_time_set = {
    .uri      = "/armed-time-set",
    .method   = HTTP_POST,
    .handler  = set_armed_time_post_handler,
    .user_ctx = NULL
};

/**
 * Initializes the webserver, setting up the HTTP URI handlers.
 */
void webserver_init(void) {
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    ESP_LOGI(TAG, "Webserver initialized");

    if (httpd_start(&server, &config) == ESP_OK) {
        httpd_register_uri_handler(server, &index_page);  // Register the root path
        httpd_register_uri_handler(server, &capture);
        httpd_register_uri_handler(server, &wifi_time_set);
        httpd_register_uri_handler(server, &armed_time_set);
    }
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
