#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/printk.h>
#include <zephyr/sys/util.h>

#include <inttypes.h>

#include "pir.h"

LOG_MODULE_REGISTER(PIR);

/* Ensure the PIR sensor is configured with the correct pin in the device tree */
#define PIR0_NODE   DT_NODELABEL(pir_sensor)

#if !DT_NODE_HAS_STATUS(PIR0_NODE, okay)
#error "Unsupported configuration: pir0 alias must be defined in the device tree"
#endif

static const struct gpio_dt_spec pir_sensor = 
        GPIO_DT_SPEC_GET_OR(PIR0_NODE, gpios, {0});

struct gpio_callback pir_cb_data;


static void (* callback)(void) = NULL;    /**< The pointer to the user callback */


void pir_callback(const struct device *dev, struct gpio_callback *cb,
                            uint32_t pins) {
    printk("PIR triggered at %" PRIu32 "\n", k_cycle_get_32());

    if (callback != NULL) {     /* if a callback is defined, execute it */
        (*callback)();
    }
    else {
        printk("no user callback registered\n");
    }
}


int setup_pir( void (* callback_function)(void) ) {
    if (!gpio_is_ready_dt(&pir_sensor)) {
        printk("Error: PIR device %s is not ready\n", pir_sensor.port->name);
        return -1;
    }

    int ret = gpio_pin_configure_dt(&pir_sensor, GPIO_INPUT);
    if (ret != 0) {
        printk("Error %d: failed to configure %s pin %d\n", ret, pir_sensor.port->name, pir_sensor.pin);
        return ret;
    }

    ret = gpio_pin_interrupt_configure_dt(&pir_sensor, GPIO_INT_EDGE_TO_ACTIVE);
    if (ret != 0) {
        printk("Error %d: failed to configure interrupt on %s pin %d\n", ret,
        pir_sensor.port->name, pir_sensor.pin);
        return ret;
    }

    gpio_init_callback(&pir_cb_data, pir_callback, BIT(pir_sensor.pin));
    ret = gpio_add_callback(pir_sensor.port, &pir_cb_data);

    if (ret != 0) {
        printk("Error adding callback");
        return ret;
    }


    printk("Set up PIR at %s pin %d\n", pir_sensor.port->name, pir_sensor.pin);
    
    /* register the user callback */
    callback = *callback_function;

    return 0;
}