#include <zephyr/device.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/logging/log.h>

#include "spi_bridge.h"
#include "rtc.h"

#include <sys/time.h>
#include <stdlib.h>


LOG_MODULE_REGISTER(spi_bridge);


#define SPI1_NODE   DT_NODELABEL(spi1)

static const struct device *spi_dev = DEVICE_DT_GET(SPI1_NODE);

#define SPI_BRIDGE_STACK_SIZE 1024
K_THREAD_STACK_DEFINE(spi_bridge_stack_area, SPI_BRIDGE_STACK_SIZE);

static struct spi_config spi_cfg = {
  .frequency = 1625000U,
  .operation = SPI_WORD_SET(8) | SPI_TRANSFER_MSB | SPI_OP_MODE_MASTER |
               SPI_MODE_CPOL | SPI_MODE_CPHA, /* mode 3 */
};

#define HANDSHAKE_NODE  DT_ALIAS(handshake)

static const struct gpio_dt_spec handshake_signal =
    GPIO_DT_SPEC_GET_OR(HANDSHAKE_NODE, gpios, {0});


#if !DT_NODE_HAS_STATUS(HANDSHAKE_NODE, okay)
#error                                                                         \
    "Unsupported configuration: handshake alias must be defined in the device tree"
#endif



struct gpio_callback handshake_cb_data;

static struct k_queue spi_bridge_queue;

/* The thread that will run the bridge server */
struct k_thread spi_bridge_thread;


/* buffers to hold the transmitted and received packets */
static protocol_packet_t rx_packet;
static protocol_packet_t tx_packet;

/* The following complicated buffers are needed for the way Zephyr does SPI */

struct spi_buf rx_bufs[] = {
    {
        .buf = &rx_packet, .len = sizeof(protocol_packet_t)
    }
};

struct spi_buf_set rx_buffer = {
    .buffers = rx_bufs,
    .count = 1,
};

struct spi_buf tx_bufs[] = {
    {
        .buf = &tx_packet, .len = sizeof(protocol_packet_t)
    }
};

struct spi_buf_set tx_buffer = {
    .buffers = tx_bufs,
    .count = 1,
};

/* The type of message that can be put on the SPI bridge queue */
struct queue_msg {
  void *reserved;
  spi_bridge_msg_t msg;
};


/**
 * Queue a packet at the front of the queue to be sent next
 */
static int spi_bridge_send_packet_immediate(protocol_packet_t *packet) {
  spi_bridge_msg_t *msg = malloc(sizeof(spi_bridge_msg_t));
  if (msg == NULL)
    return -1;

  memcpy(&(msg->packet), packet, sizeof(protocol_packet_t));
  msg->id = 0;
  msg->callback = NULL;

  return k_queue_alloc_prepend(&spi_bridge_queue, msg);
}



int spi_bridge_send_msg(uint32_t cmd, struct tm *payload,
                                     uint32_t id,
                                     void (*cb)(uint32_t id, int result)) {

    /* This memory is freed in the main task */
    spi_bridge_msg_t *msg = malloc(sizeof(spi_bridge_msg_t));
    if (msg == NULL) return -1;

    msg->packet.command = cmd;
    if (payload != NULL) {
        msg->packet.sec = payload->tm_sec;
        msg->packet.min = payload->tm_min;
        msg->packet.hour = payload->tm_hour;
        msg->packet.day = payload->tm_mday;
        msg->packet.month = payload->tm_mon;
        msg->packet.year = payload->tm_year;
    }
    msg->id = id;
    msg->callback = cb;

    return k_queue_alloc_append(&spi_bridge_queue, msg);

    return 0;
}


/**
 * Process the packet. It takes the packet that was just received and sets the 
 * reply packet.
 * 
 * @returns 1 if the packet was a response status code and the user callback
 *      should executed. O if the packet was none, and 2 if there is a reply
 *      packet.
 */
static int process_result(protocol_packet_t *received_packet, protocol_packet_t *reply_packet) {
    int ret = 0;
    struct tm time;

    /* extract the set time from the received packet */
    switch (received_packet->command) {
        case SET_TIME:
        case SET_ARM_ON_TIME:
        case SET_ARM_OFF_TIME:
        case SET_WIFI_ON_TIME:
        case SET_WIFI_OFF_TIME:
            time.tm_sec = received_packet->sec;
            time.tm_min = received_packet->min;
            time.tm_hour = received_packet->hour;
            time.tm_mday = received_packet->day;
            time.tm_mon = received_packet->month;
            time.tm_year = received_packet->year;
            break;
    }

    switch(received_packet->command) {
        case SET_TIME:
            ret = rtc_set_time_(&time);
            break;

        case GET_TIME:
            ret = rtc_get_time_(&time);
            break;

        case SET_ARM_ON_TIME:
            ret = rtc_set_armed_on_time(&time);
            break;

        case SET_ARM_OFF_TIME:
            ret = rtc_set_armed_off_time(&time);
            break;

        case GET_ARM_ON_TIME:
            ret = rtc_get_armed_times(&time, NULL);
            break;

        case GET_ARM_OFF_TIME:
            ret = rtc_get_armed_times(NULL, &time);

        case SET_WIFI_ON_TIME:
            ret = rtc_set_wifi_on_time(&time);
            break;

        case SET_WIFI_OFF_TIME:
            ret = rtc_set_wifi_off_time(&time);
            break;

        case GET_WIFI_ON_TIME:
            ret = rtc_get_wifi_times(&time, NULL);
            break;
        
        case GET_WIFI_OFF_TIME:
            ret = rtc_get_wifi_times(NULL, &time);
            break;

        case CAPTURE_IMAGE:
            ret = -1;   /* Not implemented */
            break;

        case TURN_WIFI_ON:
            ret = -1;   /* Not implemented */
            break;

        case TURN_WIFI_OFF:
            ret = -1;   /* Not implemented */
            break;
        
        case FUZZ_NONE:
            /* do nothing */
            return 0;
        
        case FUZZ_OK:
        case FUZZ_ERROR:
            return 1;
            break;
        
        default:
            return 0;   // ignore unrecognised packets
    }

    /* handle the reply packet */
    memset(reply_packet, 0, sizeof(protocol_packet_t));

    if (ret == 0) {
        reply_packet->command = FUZZ_OK;
    }
    else {
        reply_packet->command = FUZZ_ERROR;
    }

    /* put the times in the reply_packet packet */
    switch (received_packet->command) {
        case GET_TIME:
        case GET_ARM_ON_TIME:
        case GET_ARM_OFF_TIME:
        case GET_WIFI_ON_TIME:
        case GET_WIFI_OFF_TIME:
            reply_packet->sec = time.tm_sec;
            reply_packet->min = time.tm_min;
            reply_packet->hour = time.tm_hour;
            reply_packet->day = time.tm_mday;
            reply_packet->month = time.tm_mon;
            reply_packet->year = time.tm_year;
        break;
    }
    return 2;
}


/**
 * The SPI bridge server. It runs continuously and handles the passing of
 * messages across the bridge. Messages are queued using the spi_bridge_send_msg
 * function. The messages are handled one at a time, and well as passing back
 * response codes over the bridge.
 */
static void spi_bridge_task(void *args, void *args1, void *args2) {
    spi_bridge_msg_t *msg;
    int ret;

    while (true) {
        /* wait forever until we have a message to send */
        struct queue_msg *qmesg =
            (struct queue_msg *) k_queue_get(&spi_bridge_queue, K_FOREVER);

        LOG_INF("Sending pending SPI message");

        msg = &(qmesg->msg);

        /* copy the packet into the tx biffer */
        memcpy(tx_buffer.buffers->buf, &(msg->packet), sizeof(protocol_packet_t));

        ret = spi_transceive(spi_dev, &spi_cfg, &tx_buffer, &rx_buffer);
        if (ret != 0) {
            LOG_ERR("Could not make SPI transaction");
        }

        /* need to process the received packet */
        protocol_packet_t reply; /**< The packet to send back */

        protocol_packet_t *received =
            (protocol_packet_t *) rx_buffer.buffers->buf;

        ret = process_result(received, &reply);
        if (ret == 1) {
            /* A status packet */
            /* execute the callback */
            int r = 1;
            if (received->command == FUZZ_OK)
                r = 0;
            else if (received->command == ERROR)
                r = -1;

            if (msg->callback != NULL) {
                msg->callback(msg->id, r);
            }

        } else if (ret == 2) {
            /*there is a response packet to send back */
            spi_bridge_send_packet_immediate(&reply);
        }

        /* free the msg pointer */
        if (qmesg != NULL) {
            free(qmesg);
            qmesg = NULL;
        }
    }
}


/** 
 * The interrupt handler that will be called for the SPI Handshaking, when the
 * slave device sends an output to notify this device that it wants to
 * communicate.
 */
static void spi_bridge_handshake_handler(const struct device *dev,
                                         struct gpio_callback *cb,
                                         uint32_t pins) {

    printk("SPI Bridge handshake triggered at %" PRIu32 "\n", k_cycle_get_32());


    /* just queue up an empty message if the queue is empty */
    if (k_queue_is_empty(&spi_bridge_queue) ){
        spi_bridge_send_msg(FUZZ_NONE, NULL, 0, NULL);
    }
}



int spi_bridge_init() {

    LOG_INF("Configuring the SPI Bridge");

    /* Initialise the queue */
    k_queue_init(&spi_bridge_queue);

    /* configure the handshake interrupt */
    if (!gpio_is_ready_dt(&handshake_signal)) {
        printk("Error: SPI Bridge Handshake signal\n");
        return -1;
    }

    int ret = gpio_pin_configure_dt(&handshake_signal, GPIO_INPUT);
    if (ret != 0) {
        printk("Error %d: failed to configure %s pin %d\n", ret,
               handshake_signal.port->name, handshake_signal.pin);
        return ret;
    }

    ret = gpio_pin_interrupt_configure_dt(&handshake_signal, GPIO_INT_EDGE_TO_ACTIVE);
    if (ret != 0) {
        printk("Error %d: failed to configure interrupt on %s pin %d\n", ret,
               handshake_signal.port->name, handshake_signal.pin);
        return ret;
    }

    gpio_init_callback(&handshake_cb_data, spi_bridge_handshake_handler,
                       BIT(handshake_signal.pin));
    ret = gpio_add_callback(handshake_signal.port, &handshake_cb_data);

    if (ret != 0) {
        printk("Error adding callback");
        return ret;
    }

    printk("Set up Handshake Signal at %s pin %d\n", handshake_signal.port->name, handshake_signal.pin);

    /* start the task which acts as a server */
    k_thread_create(
        &spi_bridge_thread, spi_bridge_stack_area, K_THREAD_STACK_SIZEOF(spi_bridge_stack_area),
        spi_bridge_task, NULL, NULL, NULL, 7, 0, K_NO_WAIT);

    return 0;
}