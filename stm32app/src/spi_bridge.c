
#include <device.h>
#include <drivers/spi.h>
#include <zephyr/logging/log.h>

#include "spi_bridge.h"
#include "rtc.h"
#include "camera.h"

#include <sys/time.h>


LOG_MODULE_REGISTER(spi_bridge);




#define SPI1_NODE   DT_NODELABEL(spi1)


static const struct device *spi_dev = device_get_binding(SPI1_NODE);

static struct spi_config spi_cfg {
  .frequency = 1625000,
  .operation = SPI_WORD_SET(8) | SPI_TRANSFER_MSB | SPI_OP_MODE_MASTER |
               SPI_MODE_CPOL | SPI_MODE_CPHA, /* mode 3 */
};

struct spi_buf bufs[] = {
    {
        .buf = (uint8_t *) "hello",
        .len = 13 /* number of bytes (words) */
    }
};


struct spi_buf_set tx = {
    .buffers = bufs,
    .count = 1
};

spi_write(spi_dev, spi_cfg, &tx);

int spi_transceive(const struct device *dev, const struct spi_config *config,
                   const struct spi_buf_set *tx_bufs,
                   const struct spi_buf_set *rx_bufs)

    static const char *TAG = "SPI_BRIDGE"

    extern void my_entry_point(void *, void *, void *);

K_THREAD_STACK_DEFINE(my_stack_area, MY_STACK_SIZE);
struct k_thread my_thread_data;

k_tid_t my_tid = k_thread_create(
    &my_thread_data, my_stack_area, K_THREAD_STACK_SIZEOF(my_stack_area),
    my_entry_point, NULL, NULL, NULL, MY_PRIORITY, 0, K_NO_WAIT);

#define SPI_BRIDGE_HANDSHAKE    2       /**< Pin to use for handshake */
#define SPI_BRIDGE_MOSI         12      /**< Pin to use for MOSI */
#define SPI_BRIDGE_MISO         13      /**< Pin to use for MISO */
#define SPI_BRIDGE_SCLK         15      /**< Pin to use for SCLK */
#define SPI_BRIDGE_CS           14      /**< Pin to use for CS */

#define MY_STACK_SIZE 500
#define MY_PRIORITY 5

extern void my_entry_point(void *, void *, void *);

K_THREAD_DEFINE(my_tid, MY_STACK_SIZE, my_entry_point, NULL, NULL, NULL,
                MY_PRIORITY, 0, 0);




k_queue_alloc_append(struct k_queue *queue, void *data)
k_queue_alloc_prepend()


void *k_queue_get( struct k_queue *queue, k_timeout_t timeout )




K_FOREVER

static struct k_queue spi_bridge_queue;

k_queue_init(&spi_bridge_queue);








#define SPI_BRIDGE_STACK_SIZE   1024
K_THREAD_STACK_DEFINE(spi_bridge_stack_area, SPI_BRIDGE_STACK_SIZE);

static struct k_thread spi_bridge_thread;


void spi_bridge_task(void *a, void *b, void *c) {

}



K_THREAD_DEFINE(spi_bridge_thread, )



// in main
k_tid_t my_tid = k_thread_create(
    &my_thread_data, my_stack_area, K_THREAD_STACK_SIZEOF(my_stack_area),
    my_entry_point, NULL, NULL, NULL, MY_PRIORITY, 0, K_NO_WAIT);

struct k_thread *spi_bridge_thread;





/////////

K_THREAD_STACK_DEFINE(thread_a_stack_area, STACKSIZE);
static struct k_thread thread_a_data;





/////////







/** The queue to hold pending messages to send */
static QueueHandle_t spi_bridge_queue = NULL;

/** global rx_buffer (only 1 transaction at a time) */
static void *spi_bridge_rx_buffer;




///////////////////////////////





/**
 * Queue a packet at the front of the queue to be sent next
 */
static int spi_bridge_send_packet_immediate(spi_bridge_packet_t *packet) {
    spi_bridge_mgt_t *msg = malloc(sizeof(spi_bridge_msg_t));
    if (msg == NULL) return -1;

    memcpy(msg->packet, packet, sizeof(protocol_packet_t));
    msg->id = 0;
    msg->cb = NULL;

    return k_queue_alloc_prepend(&spi_bridge_queue, msg);
}



int spi_bridge_send_msg(uint32_t cmd, struct tm *payload,
                                     uint32_t id,
                                     void (*cb)(uint32_t id, int result)) {

    /* This memory is freed in the main task */
    spi_bridge_mgt_t *msg = malloc(sizeof(spi_bridge_msg_t));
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
          struct tm time = {
            .tm_sec = received_packet->sec,
            .tm_min = received_packet->min,
            .tm_hour = received_packet->hour,
            .tm_mday = received_packet->day,
            .tm_mon = received_packet->month,
            .tm_year = received_packet->year
        };
        break;
    }

    switch(received_packet->command) {
        case SET_TIME:
            ret = rtc_set_time(&time);
            break;

        case GET_TIME:
            ret = rtc_get_time(&time);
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
        
        case NONE:
            /* do nothing */
            return 0;
        
        case OK:
        case ERROR:
            return 1;
            break;
        
        default:
            return 0;   // ignore unrecognised packets
    }

    /* handle the reply packet */
    memset(reply_packet, 0, sizeof(protocol_packet_t));

    if (ret == 0) {
        reply_packet->command = OK;
    }
    else {
        reply_packet->command = ERROR;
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


struct queue_msg {
    void *reserved;
    spi_bridge_msg_t msg;
}


static protocol_packet_t rx_packet;
static protocol_packet_t tx_packet;



struct spi_buf rx_bufs[] = {
    {
        .buf = &rx_packet,
        .len = sizeof(protocol_packet_t);
    }
};

struct spi_buf_set rx_buffer = {
    .buffers = rx_bufs,
    .count = 1,
};


struct spi_buf tx_bufs[] = {
    {
        .buf = &tx_packet,
        .len = sizeof(protocol_packet_t);
    }
};

struct spi_buf_set tx_buffer = {
    .buffers = tx_bufs,
    .count = 1,
};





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

        msg = qmesg->msg;

        /* copy the packet into the tx biffer */
        memcpy(tx.buffer.buffers->buf, &(msg->packet));

        ret = spi_transceive(spi_dev, &spi_cfg, &tx_buffer, &rx_buffer);
        if (ret != 0) {
            LOG_ERR("Could not make SPI transaction");
        }

        /* need to process the received packet */
        protocol_packet_t reply; /**< The packet to send back */

        protocol_packet_t *received =
            (protocol_packet_t *) rx_buffer.buffers.buf;

        /* need to process the response */
        protocol_packet_t reply; /**< The packet to send back */
        protocol_packet_t *received =
            (protocol_packet_t *)received_trans->rx_buffer;

        ret = process_result(received, &reply);
        if (ret == 1) {
            /* A status packet */
            /* execute the callback */
            int r = 1;
            if (received->command == OK)
                r = 0;
            else if (received->command == ERROR)
                r = -1;

            spi_bridge_msg_t *cb_msg =
                (spi_bridge_msg_t *) received_trans->user;
            *(cb_msg->callback)(cb_msg->id, r);
        } else if (ret == 2) {
            /*there is a response packet to send back */
            spi_bridge_send_packet_immediate(&reply);
        }

        /* free the msg pointer */
        if (msg != NULL) {
            free(msg);
            msg = NULL;
        }
    }
}


struct k_thread spi_bridge_thread;
K_THREAD_STACK_DEFINE(spi_bridge_stack_area, SPI_BRIDGE_STACK_SIZE);

int spi_bridge_init() {

    LOG_INF("Configuring the SPI Bridge");

    /* Initialise the queue */
    k_queue_init(&spi_bridge_queue);



    /* configure the handshake interrupt */

    


    /* start the task which acts as a server */
    k_tid_t sb_id = k_thread_create(
        &spi_bridge_thread, spi_bridge_stack_area, K_THREAD_STACK_SIZEOF(spi_bridge_stack_area),
        spi_bridge_task, NULL, NULL, NULL, 7, 0, K_NO_WAIT);
    


    ret = spi_slave_initialize(HSPI_HOST, &buscfg, &slvcfg, SPI_DMA_CH_AUTO);
    assert(ret == ESP_OK);

    ESP_LOGI(TAG, "Configuring GPIO %" PRIu32 " for SPI handshake");

    gpio_config_t io_conf = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = BIT64(GPIO_HANDSHAKE),
    };

    gpio_config(&io_conf);

    /* Enable pull-ups on SPI lines so we don't detect rogue pulses when no
     * master is connected. */
    gpio_set_pull_mode(GPIO_MOSI, GPIO_PULLUP_ONLY);
    gpio_set_pull_mode(GPIO_SCLK, GPIO_PULLUP_ONLY);
    gpio_set_pull_mode(GPIO_CS, GPIO_PULLUP_ONLY);

  
    return 0;
}