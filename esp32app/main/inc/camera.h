/**
 * Initialise the Camera
 * @return ESP_OK on sucess, or ESP_FAIL if the camera could not initialise
 */
esp_err_t camera_init();


/**
 * Capture an image from the camera and save the JPEG to storage
 * @return ESP_OK if the image was stored successfully, or ESP_FAIL if thee
 *      image could not be saved
 */
esp_err_t camera_capture();
