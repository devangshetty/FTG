#include <ctype.h>
#include <stdlib.h>

#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#include <inttypes.h>

#include "pir.h"

const struct device *const distance_sensor = DEVICE_DT_GET_ONE(st_vl53l1x);
struct sensor_value distance_sensor_value;


#define APP_QUEUE_STACK_SIZE    512
K_THREAD_STACK_DEFINE(app_queue_stack_area, APP_QUEUE_STACK_SIZE);

struct k_work_q app_work_q;


static struct k_work distance_fetch_work;
static struct k_work distance_get_work;


static int get_distance_flag = 0;
static int take_photo_flag = 0;

typedef struct stats {
    int number_photos;
    int number_pir_triggers;
    int number_distance_triggers;
} stats_t;

static volatile stats_t *global_stats;


static void print_stats(stats_t *stats) {
    printk("# photos: %i, # PIR triggers: %i, # Distance Triggers: %i",
    stats->number_photos, stats->number_pir_triggers, stats->number_distance_triggers);
}

static void stats_update_photos(stats_t *stats) {
    stats->number_photos += 1;
}

static void stats_update_pir(stats_t *stats) {
    stats->number_pir_triggers += 1;
}

static void stats_update_distance(stats_t *stats) {
    stats->number_distance_triggers += 1;
}


static void distance_fetch_worker(struct k_work *work) {
    printk("fetching distance\n");
}

static void distance_get_worker(struct k_work *work) {
    printk("getting distance\n");
}


void pir_cb() {
    printk("in PIR callback\n");

    get_distance_flag = 1;
    stats_update_pir(global_stats);

    printk("leaving pir cb\n");
}


int setup_distance_sensor(const struct device *dev) {
    if (!device_is_ready(dev)) {
        printk("Distance Sensor not ready\n");
        return -1;
    }
    return 0;

    /* initialise the workers */
    k_work_init(&distance_fetch_work, distance_fetch_worker);
    k_work_init(&distance_get_work, distance_get_worker);
}


void process_distance(double distance_mm) {
    if (distance_mm <= 10000.0) {
        take_photo_flag = 1;
        stats_update_distance(global_stats);
    }
}

#define SIGNAL_NODE  DT_ALIAS(esp32_signal)

#if !DT_NODE_HAS_STATUS(SIGNAL_NODE, okay)
#error                                                                         \
    "Unsupported configuration: esp signal alias must be defined in the device tree"
#endif

static const struct gpio_dt_spec esp_signal =
    GPIO_DT_SPEC_GET_OR(SIGNAL_NODE, gpios, {0});

int main() {

    if (!gpio_is_ready_dt(&esp_signal)) {
        printk("Couldn't Setup ESP Signal");
    }

    int ret = gpio_pin_configure_dt(&esp_signal, GPIO_OUTPUT_ACTIVE);
    if (ret < 0) {
        return 0;
    }




    setup_pir(pir_cb);

    setup_distance_sensor(distance_sensor);


    // allocate space for the stats
    // global_stats = malloc(sizeof(stats_t));




    while (true) {
        if (get_distance_flag == 1) {
            ret = sensor_sample_fetch(distance_sensor);
            if (ret != 0) {
                printk("sensor_sample_fetch failed ret %d\n", ret);
            }

            ret = sensor_channel_get(distance_sensor, SENSOR_CHAN_DISTANCE,
                &distance_sensor_value);
            
            if (ret != 0) {
                printk("sensor_channel_get SENSOR_CHAN_DISTANCE failed ret%d\n", ret);
            }

            double distance = sensor_value_to_double(&distance_sensor_value);
            printk("distance is %f mm\n", *( (double *) distance_sensor_value.val1));

            get_distance_flag = 0;

            process_distance(distance);
        }

        if (take_photo_flag == 0) {
            gpio_pin_set_dt(&esp_signal, 0);
        }


        if (take_photo_flag == 1) {

            // send command to take the photo
            printk("Signalling ESP32\n");
            gpio_pin_set_dt(&esp_signal, 1);

            stats_update_photos(global_stats);

            take_photo_flag = 0;
        }




        k_sleep(K_MSEC(500));
    }
}

