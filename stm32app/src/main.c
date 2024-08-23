#include <ctype.h>
#include <stdlib.h>

#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#include <inttypes.h>

#include "pir.h"

const struct device *const distance_sensor = DEVICE_DT_GET_ONE(st_vl53l1x);
struct sensor_value distance_sensor_value;


void pir_cb() {
    printk("in pir_cb\n");

    int ret = sensor_sample_fetch(distance_sensor);
    if (ret != 0) {
        printk("sensor_sample_fetch failed ret %d\n", ret);
    }

    ret = sensor_channel_get(distance_sensor, SENSOR_CHAN_PROX, &distance_sensor_value);
    if (ret != 0) {
        printk("sensor_channel_get SENSOR_CHAN_PROX failed ret %d\n", ret);
    }
    printk("prox is %d\n", distance_sensor_value.val1);

    ret = sensor_channel_get(distance_sensor, SENSOR_CHAN_DISTANCE, &distance_sensor_value);
    if (ret != 0) {
        printk("sensor_channel_get SENSOR_CHAN_DISTANCE failed ret %d\n", ret);
    }
    printk("distance is %.3fm\n", sensor_value_to_double(&distance_sensor_value));
}


int setup_distance_sensor(const struct device *dev) {
    if (!device_is_ready(dev)) {
        printk("Distance Sensor not ready\n");
        return -1;
    }
    return 0;
}


int main() {
    setup_pir(pir_cb);

    setup_distance_sensor(distance_sensor);

    while (true) {
        // k_sleep(K_MSEC(1000));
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


