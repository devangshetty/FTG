#include <esp_log.h>
#include "esp_timer.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#include "camera.h"


#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *TAG = "GPIO";

#define GPIO_INPUT_IO_0 33
#define GPIO_INPUT_PIN_SEL  ((1ULL << GPIO_INPUT_IO_0) )

#define ESP_INTR_FLAG_DEFAULT 0

/* Queue to handle gpio events */
static QueueHandle_t gpio_event_queue = NULL;

/* Simple interrupt handler to add a task to the queue */
static void IRAM_ATTR gpio_isr_handler(void *arg) {
  uint32_t gpio_num = (uint32_t) arg;
  xQueueSendFromISR(gpio_event_queue, &gpio_num, NULL);
}


static int64_t gpio_last_event_time = 0;


/*
The GPIO task. It repeatedly takes the gpio number from the queue and
then executes the correct function
*/
static void gpio_task(void *arg) {
  uint32_t gpio_num;
  


  while(true) {
    if (xQueueReceive(gpio_event_queue, &gpio_num, portMAX_DELAY)) {

      ESP_LOGI(TAG, "Received Interrupt on Pin: %" PRIu32 "", gpio_num);

      switch(gpio_num) {
        case GPIO_INPUT_IO_0:
          int64_t time = esp_timer_get_time();
          ESP_LOGI(TAG, "Trigger at %" PRIi64 "", time);
          if (time - gpio_last_event_time > 1000000){
            camera_capture(NULL, 0, NULL);
            gpio_last_event_time = time;
          }
          break;
      }
      
    }
  }
}


esp_err_t gpio_init() {

    ESP_LOGI(TAG, "Configuring GPIO 33 as input, trigger ISR on POS edge");

  /* Configure the input pin to trigger on a raising edge */

  gpio_config_t io_conf = {};

  // interrupt of rising edge
  io_conf.intr_type = GPIO_INTR_POSEDGE;
  // bit mask of the pins,
  io_conf.pin_bit_mask = GPIO_INPUT_PIN_SEL;
  // set as input mode
  io_conf.mode = GPIO_MODE_INPUT;
  // enable pull-down mode
  io_conf.pull_down_en = 1;
  gpio_config(&io_conf);

  /* create the queue to handle GPIO inputs from ISR */
  gpio_event_queue = xQueueCreate(10, sizeof(uint32_t));

  /* start the GPIO task */
  xTaskCreate(gpio_task, "gpio_task", 2048, NULL, 10, NULL);

  /* Install the GPIO ISR service */
  //gpio_install_isr_service(ESP_INTR_FLAG_DEFAULT);
  /* Add handler for our chosen GPIO */
  gpio_isr_handler_add(GPIO_INPUT_IO_0, gpio_isr_handler,
                       (void *)GPIO_INPUT_IO_0);


  return ESP_OK;
}
