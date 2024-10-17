#include "esp_log.h"
#include "esp_http_server.h"
#include "cJSON.h"
#include "webserver.h"
#include "camera.h"
#include "time.h"
#include "rtc.h"
#include "filesystem.h"
#include "wifi.h"
#include "gpio.h"


static const char *TAG = "webserver";
httpd_handle_t server = NULL;

/* HTML code to be served */
"<style>"
"        body {"
"            font-family: 'Arial', sans-serif;"
"            background-color: #f0f0f0;"
"            margin: 0;"
"            padding: 0;"
"            display: flex;"
"            flex-direction: column;"
"            justify-content: center;"
"            align-items: center;"
"            min-height: 100vh;" 
"            overflow-y: auto;"  
"            overflow-x: hidden;"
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
"            width: 100%;"
"        }"
"        img {"
"            width: 100%;"
"            height: auto;"
"            border-radius: 10px;"
"            margin: 20px 0;"
"        }"
"        .buttons {"
"            margin-top: 20px;"
"            display: flex;"
"            justify-content: center;"
"            flex-wrap: wrap;"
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
"            position: relative;" 
"            width: 100%;"
"            text-align: center;"
"        }"
"        .input-section {"
"            margin-top: 20px;"
"            display: flex;"
"            justify-content: center;"
"            flex-wrap: wrap;"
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
"            margin-bottom: 10px;"
"        }"
"        .image-list {"
"            margin-top: 20px;"
"        }"
"        .image-list a {"
"            display: block;"
"            margin-bottom: 10px;"
"            color: #007BFF;"
"            text-decoration: none;"
"        }"
"        .image-list a:hover {"
"            text-decoration: underline;"
"        }"
"        @media (max-width: 600px) {"
"            h1 { font-size: 2rem; }"
"            .container { padding: 10px; }"
"            .btn { padding: 10px 15px; font-size: 0.8rem; }"
"            .input-section {"
"                flex-direction: column;"
"                align-items: center;"
"            }"
"            .input-section label, .input-section input {"
"                margin-bottom: 10px;"
"                width: 100%;"
"                text-align: left;"
"            }"
"        }"
"        @media (max-width: 400px) {"
"            h1 {"
"                font-size: 1.8rem;"
"            }"
"            .btn {"
"                padding: 8px 12px;"
"                font-size: 0.75rem;"
"            }"
"        }"
"</style>"
"<body>"
"    <header><h1>FuzzTrapGamma - Camera Control</h1></header>"
"    <div class=\"container\">"
"        <h2>Live Camera Feed</h2>"
"        <img src=\"/camera.jpg\" alt=\"Camera Image\" id=\"cameraImage\" style=\"display: none;\">"
"        <div class=\"buttons\">"
"            <button class=\"btn\" onclick=\"showLiveCamera()\">Show Live Camera Feed</button>"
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
"        <div class=\"image-list\">"
"            <h3>Saved Images</h3>"
"            <div id=\"imagesList\"></div>"
"        </div>"
"        <div class=\"input-section\">"
"            <h3>Set WiFi Credentials</h3>"
"            <label for=\"wifi-ssid\">WiFi SSID:</label>"
"            <input type=\"text\" id=\"wifi-ssid\" />"
"            <label for=\"wifi-password\">WiFi Password:</label>"
"            <input type=\"password\" id=\"wifi-password\" />"
"            <button class=\"btn btn-secondary\" onclick=\"setWifiCredentials()\">Set WiFi Credentials</button>"
"        </div>"
"    </div>"
"    <footer>&copy; 2024 FuzzTrapGamma</footer>"
"    <script>"
"        function showLiveCamera() {"
"            const cameraImage = document.getElementById('cameraImage');"
"            cameraImage.style.display = 'block';"
"            cameraImage.src = '/camera.jpg?t=' + new Date().getTime();"
"            setInterval(() => { "
"               cameraImage.src = '/camera.jpg?t=' + new Date().getTime();"
"            }, 5000); // Refresh every 5 seconds"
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
"        function loadImages() {"
"            fetch('/list-images')"
"                .then(response => response.json())"
"                .then(data => {"
"                    const imagesList = document.getElementById('imagesList');"
"                    imagesList.innerHTML = '';"
"                    data.forEach(image => {"
"                        const link = document.createElement('a');"
"                        link.href = `/images/${image}`;"
"                        link.innerText = image;"
"                        link.target = '_blank';"
"                        imagesList.appendChild(link);"
"                        imagesList.appendChild(document.createElement('br'));"
"                    });"
"                });"
"        }"
"        function setWifiCredentials() {"
"            let ssid = document.getElementById('wifi-ssid').value;"
"            let password = document.getElementById('wifi-password').value;"
"            fetch('/set-wifi-credentials', {"
"                method: 'POST',"
"                headers: { 'Content-Type': 'application/json' },"
"                body: JSON.stringify({ ssid: ssid, password: password })"
"            })"
"            .then(response => response.text())"
"            .then(data => {"
"                // Show success message in alert"
"                alert(data);"
""
"                // Optionally clear the input fields"
"                document.getElementById('wifi-ssid').value = '';"
"                document.getElementById('wifi-password').value = '';"
""
"                // Create a message div to inform the user"
"                const messageDiv = document.createElement('div');"
"                messageDiv.innerHTML = '<p>WiFi credentials updated successfully! Restarting WiFi... Please reconnect to the new network.</p>';"
"                document.body.appendChild(messageDiv);  // Display message on the webpage"
"            })"
"            .catch(error => {"
"                console.error('Error:', error);"
"                alert('Failed to set WiFi credentials. Please try again.');"
"            });"
"        }"

"        loadImages();"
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

esp_err_t capture_get_handler(httpd_req_t *req) {
    ESP_LOGI(TAG, "Capturing image");

    uint8_t *image_buffer = NULL;
    size_t image_size = 0;

    // Use the camera_capture_temp function to capture the image in a buffer
    esp_err_t ret = camera_capture_temp(&image_buffer, &image_size);
    if (ret != ESP_OK || image_buffer == NULL || image_size == 0) {
        ESP_LOGE(TAG, "Failed to capture image");
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    // Send the image as the response
    httpd_resp_set_type(req, "image/jpeg");
    httpd_resp_send(req, (const char *)image_buffer, image_size);

    // Free the buffer 
    free(image_buffer);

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

/* HTTP GET handler for listing images from the filesystem */
esp_err_t list_images_handler(httpd_req_t *req) {
    ESP_LOGI(TAG, "Listing images");

    fs_itr_t itr;
    fs_file_info_t file_info;
    esp_err_t res = filesystem_get_iterator(&itr);

    if (res != ESP_OK) {
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    cJSON *image_list = cJSON_CreateArray();

    while (filesystem_next_file(&itr, &file_info) == ESP_OK) {
        cJSON_AddItemToArray(image_list, cJSON_CreateString(file_info.name));
    }

    char *json_response = cJSON_Print(image_list);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_send(req, json_response, strlen(json_response));

    cJSON_Delete(image_list);
    free(json_response);

    return ESP_OK;
}

/* HTTP GET handler for serving an image */
esp_err_t serve_image_handler(httpd_req_t *req) {
    char filepath[100];
    snprintf(filepath, sizeof(filepath), "/sdcard/%s", req->uri + 8);  // "/images/filename.jpg"

    size_t file_size;
    FILE *f = filesystem_open_to_read(filepath, &file_size);
    if (!f) {
        ESP_LOGE(TAG, "Failed to open image file: %s", filepath);
        httpd_resp_send_404(req);
        return ESP_FAIL;
    }

    httpd_resp_set_type(req, "image/jpeg");

    uint8_t *buffer = malloc(file_size);
    if (buffer) {
        filesystem_read(f, buffer, file_size);
        httpd_resp_send(req, (const char *)buffer, file_size);
        free(buffer);
    } else {
        httpd_resp_send_500(req);
        filesystem_close(f);
        return ESP_FAIL;
    }

    filesystem_close(f);
    return ESP_OK;
}

esp_err_t wifi_credentials_set_post_handler(httpd_req_t *req) {
    char content[100];
    int ret = httpd_req_recv(req, content, req->content_len);
    if (ret <= 0) {
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    // Parse JSON content
    cJSON *root = cJSON_Parse(content);
    const char *ssid = cJSON_GetObjectItem(root, "ssid")->valuestring;
    const char *password = cJSON_GetObjectItem(root, "password")->valuestring;

    // Check if SSID or password is null
    if (ssid == NULL || password == NULL) {
        httpd_resp_sendstr(req, "Invalid SSID or Password. Please try again.");
        cJSON_Delete(root);
        return ESP_FAIL;
    }

    // Save SSID and password to NVS
    esp_err_t res = wifi_save_credentials(ssid, password);
    if (res != ESP_OK) {
        ESP_LOGE(TAG, "Failed to save WiFi credentials");
        httpd_resp_sendstr(req, "Error saving WiFi credentials. Please try again.");
        cJSON_Delete(root);
        return ESP_FAIL;
    }

    cJSON_Delete(root);

    // Inform client of success
    httpd_resp_sendstr(req, "WiFi credentials set successfully. The system will restart WiFi in a few seconds. Please reconnect.");

    // Delay to ensure the response is sent before restarting WiFi
    vTaskDelay(pdMS_TO_TICKS(2000)); // Delay for 2 seconds

    // Restart WiFi to apply new credentials
    ESP_LOGI(TAG, "Restarting WiFi with new credentials...");
    wifi_stop();
    wifi_init();
    wifi_start();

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
    .uri      = "/camera.jpg",  
    .method   = HTTP_GET,
    .handler  = capture_get_handler,
    .user_ctx = NULL
};

/* URI handler for setting WiFi time */
httpd_uri_t wifi_time_set = {
    .uri      = "/wifi-time-set",
    .method   = HTTP_POST,
    .handler  = wifi_time_set_post_handler,
    .user_ctx = NULL
};

/* URI handler for setting Armed time */
httpd_uri_t armed_time_set = {
    .uri      = "/armed-time-set",
    .method   = HTTP_POST,
    .handler  = armed_time_set_post_handler,
    .user_ctx = NULL
};

/* URI handler for serving a specific image */
httpd_uri_t serve_image = {
    .uri      = "/images/*",
    .method   = HTTP_GET,
    .handler  = serve_image_handler,
    .user_ctx = NULL
};

/* URI handler for listing images */
httpd_uri_t list_images = {
    .uri      = "/list-images",
    .method   = HTTP_GET,
    .handler  = list_images_handler,
    .user_ctx = NULL
};

/* URI handler for setting WiFi credentials */
httpd_uri_t set_wifi_credentials = {
    .uri      = "/set-wifi-credentials",
    .method   = HTTP_POST,
    .handler  = wifi_credentials_set_post_handler,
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
        httpd_register_uri_handler(server, &list_images);
        httpd_register_uri_handler(server, &serve_image);
        httpd_register_uri_handler(server, &wifi_time_set);
        httpd_register_uri_handler(server, &armed_time_set);
        httpd_register_uri_handler(server, &set_wifi_credentials);  // Register new wifi handler
    }
}
