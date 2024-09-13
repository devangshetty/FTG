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


static void distance_fetch_worker(struct k_work *work) {
    printk("fetching distance\n");
    // int ret = sensor_sample_fetch(distance_sensor);
    // if (ret != 0) {
    //     printk("sensor_sample_fetch failed ret %d\n", ret);
    // }
}

static void distance_get_worker(struct k_work *work) {
    printk("getting distance\n");
    // int ret = sensor_channel_get(distance_sensor, SENSOR_CHAN_PROX, &distance_sensor_value);
    // if (ret != 0) {
    //     printk("sensor_channel_get SENSOR_CHAN_PROX failed ret %d\n", ret);
    // }
    // printk("prox is %d\n", distance_sensor_value.val1);

    // ret = sensor_channel_get(distance_sensor, SENSOR_CHAN_DISTANCE, &distance_sensor_value);
    // if (ret != 0) {
    //     printk("sensor_channel_get SENSOR_CHAN_DISTANCE failed ret %d\n", ret);
    // }
    // printk("distance is %.3fm\n",
    //        sensor_value_to_double(&distance_sensor_value));
}


void pir_cb() {
    printk("in PIR callback\n");

    get_distance_flag = 1;


    // int ret = k_work_submit_to_queue(&app_work_q, &distance_fetch_work);
    // printk("submit queue: %i\n", ret);
    // ret = k_work_submit_to_queue(&app_work_q, & distance_get_work);
    // printk("submit queue: %i\n", ret);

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

    /* Set up the app queue */
    // k_work_queue_init(&app_work_q);

    // k_work_queue_start(&app_work_q, app_queue_stack_area,
    //                    K_THREAD_STACK_SIZEOF(app_queue_stack_area),
    //                    CONFIG_SYSTEM_WORKQUEUE_PRIORITY, NULL);

    if (!gpio_is_ready_dt(&esp_signal)) {
        printk("Couldn't Setup ESP Signal");
    }

    int ret = gpio_pin_configure_dt(&esp_signal, GPIO_OUTPUT_ACTIVE);
    if (ret < 0) {
        return 0;
    }




    setup_pir(pir_cb);

    setup_distance_sensor(distance_sensor);

    while (true) {

        if (get_distance_flag == 1) {
            ret = sensor_sample_fetch(distance_sensor);
            if (ret != 0) {
                printk("sensor_sample_fetch failed ret %d\n", ret);
            }

            // ret = sensor_channel_get(distance_sensor, SENSOR_CHAN_PROX,
            //     &distance_sensor_value);
            
            // if (ret != 0) {
            //     printk("sensor_channel_get SENSOR_CHAN_PROX failed ret %d\n",ret);
            // }
            // printk("prox is %d\n", distance_sensor_value.val1);

            ret = sensor_channel_get(distance_sensor, SENSOR_CHAN_DISTANCE,
                &distance_sensor_value);
            
            if (ret != 0) {
                printk("sensor_channel_get SENSOR_CHAN_DISTANCE failed ret%d\n", ret);
            }

            double distance = sensor_value_to_double(&distance_sensor_value);
            printk("distance is %.3fmm\n", distance);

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

            take_photo_flag = 0;
        }


        k_sleep(K_MSEC(500));


    }
}


// #define DEFAULT_PASSWORD "fuzztrap"
// #define MAX_PASSWORD_ATTEMPTS   3





// static int check_passwd(char *passwd) {
//     return strncmp(passwd, DEFAULT_PASSWORD, 64);
// }


// static void ready_login(const struct shell *sh) {
//     shell_set_root_cmd("login");
//     shell_obscure_set(sh, true);
//     shell_prompt_change(sh, "login: ");
//     shell_print(sh, "\n");
// }

// static void ready_regular_commands(const struct shell *sh) {
//     z_shell_history_purge(sh->history);
//     shell_obscure_set(sh, false);
//     shell_set_root_cmd(NULL);
//     shell_prompt_change(sh, "uart:~$ ");
// }



// static int cmd_login(const struct shell *sh, size_t argc, char **argv) {
//     static uint32_t attempts;

//     if (check_passwd(argv[1]) != 0) {
//         shell_error(sh, "Incorrect password!");
//         attempts += 1;
//         if (attempts >= MAX_PASSWORD_ATTEMPTS) {
//             k_sleep(K_SECONDS(attempts));
//         }
//         return -EINVAL;
//     }

//     /* Otherwise logged in correctly */
//     ready_regular_commands();
//     attempts = 0;
//     return 0;
// }



// static int cmd_logout(const struct shell *sh, size_t argc, char **argv) {
//     ready_login();
//     return 0;
// }



// static int cmd_passwd(const struct shell *sh, size_t argc, char **argv) {


// }


// static int cmd_wifi_name(const struct shell *sh, size_t argc, char **argv) {


// }


// static int cmd_wifi_passwd(const struct shell *sh, size_t argc, char **argv) {


// }


// static int cmd_status(const struct shell *sh, size_t argc, char **argv) {

// }



// int main(void) {

//     shell_init();

//     const struct device *dev =
//         DEVICE_DT_GET(DT_CHOSEN(zephyr_shell_uart));

//     if (!device_is_ready(dev) || usb_enable(NULL)) {
//       return 0;
//     }

//     uint32_t dtr = 0;
//     while (dtr == 0) {
//       uart_line_ctrl_get(dev, UART_LINE_CTRL_DTR, &dtr);
//       k_sleep(K_MSEC(100));
//     }
// }


