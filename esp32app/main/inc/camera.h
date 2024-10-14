/**
 * @file camera.h
 * 
 * The camera module used to capture images from the image sensor attached to
 * the ESP32 board. It uses esp_camera to control the camera. First the camera
 * should be initialised with camera_init(). Thereafter images can be captured
 * with the camera_capture() function or into a temporary buffer with camera_capture_temp().
 */

#ifndef _FUZZTRAP_CAMERA
#define _FUZZTRAP_CAMERA

#include "esp_system.h"
#include "esp_err.h"
#include <stdint.h>
#include <stddef.h>

/**
 * Initialise the Camera. This must be done before any other attempt to use the
 * camera.
 * 
 * @return ESP_OK on success, or ESP_FAIL if the camera could not initialise
 */
esp_err_t camera_init();

/**
 * Capture an image from the camera and save the JPEG to storage. The filename
 * of the captured image, as well as the size of the image can be passed back to
 * the caller using the pointer parameters.
 * 
 * @param captured_filename  The filename of the image if captured, is placed in
 *      this buffer.
 * @param filename_length    The length of the buffer to store the filename into.
 * @param picture_size       A pointer to size_t that will be set to the size of
 *      the image (in bytes).
 * 
 * @return ESP_OK if the image was stored successfully, or ESP_FAIL if the
 *      image could not be saved.
 */
esp_err_t camera_capture(char *captured_filename, size_t filename_length, size_t *picture_size);

/**
 * Captures a camera image in JPEG format into an internal temporary buffer.
 * On successful completion, the buffer pointer will be updated to point to the
 * temporary image The picture_size field will be updated to contain the number
 * of bytes in the image. Its is the callers's responsibility to free the buffer
 * when it is no longer needed,
 * 
 * @param buffer    The pointer will be updated to point to the temporary image data
 * @param picture_size  The size of the picture data in the buffer
 * 
 * @returns ESP_OK if the temporary image is available, or ESP_FAIL otherwise
 */
esp_err_t camera_capture_temp(uint8_t **buffer, size_t *picture_size);

#endif
