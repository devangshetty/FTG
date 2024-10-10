#include "esp_log.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_camera.h"

#include <string.h>

#include "filesystem.h"


#define CAM_PIN_PWDN -1  // power down is not used
#define CAM_PIN_RESET -1 // software reset will be performed
#define CAM_PIN_XCLK 21
#define CAM_PIN_SIOD 26
#define CAM_PIN_SIOC 27

#define CAM_PIN_D7 35
#define CAM_PIN_D6 34
#define CAM_PIN_D5 39
#define CAM_PIN_D4 36
#define CAM_PIN_D3 19
#define CAM_PIN_D2 18
#define CAM_PIN_D1 5
#define CAM_PIN_D0 4
#define CAM_PIN_VSYNC 25
#define CAM_PIN_HREF 23
#define CAM_PIN_PCLK 22


static const char *TAG = "camera";

static camera_config_t camera_config = {
    .pin_pwdn = CAM_PIN_PWDN,
    .pin_reset = CAM_PIN_RESET,
    .pin_xclk = CAM_PIN_XCLK,
    .pin_sccb_sda = CAM_PIN_SIOD,
    .pin_sccb_scl = CAM_PIN_SIOC,

    .pin_d7 = CAM_PIN_D7,
    .pin_d6 = CAM_PIN_D6,
    .pin_d5 = CAM_PIN_D5,
    .pin_d4 = CAM_PIN_D4,
    .pin_d3 = CAM_PIN_D3,
    .pin_d2 = CAM_PIN_D2,
    .pin_d1 = CAM_PIN_D1,
    .pin_d0 = CAM_PIN_D0,
    .pin_vsync = CAM_PIN_VSYNC,
    .pin_href = CAM_PIN_HREF,
    .pin_pclk = CAM_PIN_PCLK,

    // XCLK 20MHz or 10MHz for OV2640 double FPS (Experimental)
    .xclk_freq_hz = 20000000,
    .ledc_timer = LEDC_TIMER_0,
    .ledc_channel = LEDC_CHANNEL_0,

    .pixel_format = PIXFORMAT_JPEG, // YUV422,GRAYSCALE,RGB565,JPEG
    .frame_size =
        FRAMESIZE_QVGA, // QQVGA-UXGA, For ESP32, do not use sizes above QVGA
                        // when not JPEG. The performance of the ESP32-S series
                        // has improved a lot, but JPEG mode always gives better
                        // frame rates.

    .jpeg_quality = 12, // 0-63, for OV series camera sensors, lower number
                        // means higher quality
    .fb_count = 1, // When jpeg mode is used, if fb_count more than one, the
                   // driver will work in continuous mode.
    .fb_location = CAMERA_FB_IN_PSRAM,
    .grab_mode = CAMERA_GRAB_WHEN_EMPTY,
};


static bool camera_has_initialised = false;


esp_err_t camera_init() {
  // initialize the camera
  esp_err_t err = esp_camera_init(&camera_config);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "Camera Init Failed");
    return err;
  }

  camera_has_initialised = true;

  return ESP_OK;
}


esp_err_t camera_capture(char *captured_filename, size_t filename_length, size_t *picture_size) {
  
  /* check to ensure the camera has been initialised */
  if (!camera_has_initialised) {
    ESP_LOGW(TAG, "Attempted to use camera before it was initialised");
    return ESP_FAIL;
  }

  
  
  ESP_LOGI(TAG, "Capturing Image");
  camera_fb_t *picture = esp_camera_fb_get();

  if (picture == NULL) {
    ESP_LOGE(TAG, "Camera Capture Failed");
    return ESP_FAIL;
  }

  ESP_LOGI(TAG, "Captured Image. size: %zu bytes", picture->len);


  // generate the filename here
  char *filename = "capture.jpg";

  /* Save the picture to disk here */
  //esp_err_t ret = write_file(filename, picture->buf, picture->len);
  esp_err_t ret = filesystem_write(filename, picture->buf, picture->len);
  if (ret != ESP_OK) {
    esp_camera_fb_return(picture);
    return ESP_FAIL;
  }

  if (captured_filename != NULL && filename_length > 0) {
    strncpy(captured_filename, filename, filename_length);
  }
  
  if (picture_size != NULL) {
    *picture_size = picture->len;
  }
  
  /* ensure the framebuffer is returned to the driver */
  esp_camera_fb_return(picture);

  return ESP_OK;
}


static uint8_t *temp_picture_buffer = NULL;
static size_t temp_picture_size = 0;


/**
 * Captures a camera image in JPEG format into an internal temporary buffer.
 * On successful completion, the buffer pointer will be updated to point to the
 * temporary image The picture_size field will be updated to contain the number
 * of bytes in the image
 */
esp_err_t camera_capture_temp(uint8_t **buffer, size_t *picture_size) {
  /* check to ensure the camera has been initialised */
  if (!camera_has_initialised) {
    ESP_LOGW(TAG, "Attempted to use camera before it was initialised");
    return ESP_FAIL;
  }

  ESP_LOGI(TAG, "Capturing Image");
  camera_fb_t *picture = esp_camera_fb_get();

  if (picture == NULL) {
    ESP_LOGE(TAG, "Camera Capture Failed");
    return ESP_FAIL;
  }

  ESP_LOGI(TAG, "Captured Image. size: %zu bytes", picture->len);

  if (temp_picture_buffer == NULL || temp_picture_size < picture->len) {
    free(temp_picture_buffer);  // safe to call free on NULL pointer
    temp_picture_buffer = malloc(picture->len);
    if (temp_picture_buffer == NULL) {
      esp_camera_fb_return(picture);
      return ESP_FAIL;
    }
    temp_picture_size = picture->len;
  }

  /* copy the picture into the buffer */
  memcpy(temp_picture_buffer, picture->buf, picture->len);

  *buffer = temp_picture_buffer;
  *picture_size = picture->len;
  
  /* ensure the framebuffer is returned to the driver */
  esp_camera_fb_return(picture);

  return ESP_OK;
}


// management thread to clear the buffer after a period of inactivity
// also to handle the taking of the photos