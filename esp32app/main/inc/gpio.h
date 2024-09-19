#ifndef _FUZZTRAP_GPIO
#ifndef _FUZZTRAP_GPIO

#include "esp_system.h"

/**
 * Initialise the GPIO pins used for inputs and outputs, and register interrupts.
 * Currently there is no way to customise the callbacks or set different pins,
 * this may come in the future.
 * 
 * @returns ESP_OK on success or ESP_FAIL on failure
 */
esp_err_t gpio_init();

#endif