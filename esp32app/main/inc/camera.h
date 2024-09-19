#ifndef _FUZZTRAP_CAMERA
#define _FUZZTRAP_CAMERA

/**
 * Initialise the Camera. This must be done before any other attempt to use the
 * camera.
 * @return ESP_OK on sucess, or ESP_FAIL if the camera could not initialise
 */
esp_err_t camera_init();


/**
 * Capture an image from the camera and save the JPEG to storage
 * 
 * @param captured_filename  The filename of the image if captured, is placed in this buffer
 * @param filename_length    The length of the buffer to store the filename into
 * 
 * @return ESP_OK if the image was stored successfully, or ESP_FAIL if thee
 *      image could not be saved
 */
esp_err_t camera_capture(const char *captured_filename, size_t filename_length);

#endif