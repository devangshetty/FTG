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

/* HTTP GET handler for serving the HTML page */
esp_err_t index_get_handler(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, index_html, strlen(index_html));
    return ESP_OK;
}

/* HTTP GET handler for capturing and returning a camera image */
esp_err_t capture_get_handler(httpd_req_t *req)
{
    ESP_LOGI(TAG, "Capturing image");
    
    //camera_fb_t *pic = esp_camera_fb_get();  // Capture the image
    // if (!pic) {
    //     ESP_LOGE(TAG, "Camera capture failed");
    //     httpd_resp_send_500(req);
    //     return ESP_FAIL;
    // }

    // Send the image back in the HTTP response
    httpd_resp_set_type(req, "image/jpeg");
    httpd_resp_set_hdr(req, "Content-Disposition", "inline; filename=capture.jpg");
    //httpd_resp_send(req, (const char *)pic->buf, pic->len);

    // Return the frame buffer back
    //esp_camera_fb_return(pic);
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

/**
 * Initializes the webserver, setting up the HTTP URI handlers.
 */
void webserver_init(void) {
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    ESP_LOGI(TAG, "Webserver initialized");

    if (httpd_start(&server, &config) == ESP_OK) {
        httpd_register_uri_handler(server, &index_page);  // Register the root path
        httpd_register_uri_handler(server, &capture);
    }
}

/**
 * Starts the webserver.
 */
void webserver_start(void) {
    if (server == NULL) {
        webserver_init();
    }
    ESP_LOGI(TAG, "Webserver started");
}

/**
 * Stops the webserver.
 */
void webserver_stop(void) {
    if (server) {
        httpd_stop(server);
        server = NULL;
    }
    ESP_LOGI(TAG, "Webserver stopped");
}
