#include <ctype.h>
#include <stdlib.h>

#include <zephyr/kernel.h>

#include <inttypes.h>

#include "pir.h"

void pir_cb() { printk("in pir_cb\n"); }

int main() {
  setup_pir(pir_cb);

  while (true) {
    // printk("hi\n");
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


