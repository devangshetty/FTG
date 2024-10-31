
#include "driver/gpio.h"
#include "driver/spi_slave.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include <esp_log.h>
#include "string.h"

#include "spi_bridge.h"
#include "rtc.h"
#include "camera.h"
#include "wifi.h"
#include "webserver.h"

#include <sys/time.h>

static const char *TAG = "SPI_BRIDGE";


#define SPI_BRIDGE_HANDSHAKE    2       /**< Pin to use for handshake */
#define SPI_BRIDGE_MOSI         12      /**< Pin to use for MOSI */
#define SPI_BRIDGE_MISO         13      /**< Pin to use for MISO */
#define SPI_BRIDGE_SCLK         15      /**< Pin to use for SCLK */
#define SPI_BRIDGE_CS           14      /**< Pin to use for CS */

/** The queue to hold pending messages to send */
static QueueHandle_t spi_bridge_queue = NULL;

/** global rx_buffer (only 1 transaction at a time) */
static void *spi_bridge_rx_buffer;

/**
 * Queue a packet at the front of the queue to be sent next
 */
static int spi_bridge_send_packet_immediate(protocol_packet_t *packet) {
    spi_bridge_msg_t *msg =
        heap_caps_malloc(sizeof(spi_bridge_msg_t), MALLOC_CAP_DMA);
    if (msg == NULL) return -1;

    memcpy(&(msg->packet), packet, sizeof(protocol_packet_t));
    msg->id = 0;
    msg->callback = NULL;

    xQueueSendToFront(spi_bridge_queue, &msg, 0);

    return 0;
}



int spi_bridge_send_msg(uint32_t cmd, struct tm *payload,
                                     uint32_t id,
                                     void (*cb)(uint32_t id, int result)) {


    /* This memory is freed in the main task */
    spi_bridge_msg_t *msg = heap_caps_malloc(sizeof(spi_bridge_msg_t), MALLOC_CAP_DMA);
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

    xQueueSend(spi_bridge_queue, &msg, 0);

    return 0;
}





/**
 * Set up the transaction. This function takes a message and prepares the
 * contained packet to be sent across the bridge.
 */
static void setup_transaction(spi_slave_transaction_t *t, spi_bridge_msg_t *msg) {
    memset(t, 0, sizeof(spi_slave_transaction_t));
    t->length = sizeof(protocol_packet_t) * 8;
    t->user = (void *) msg;          // store a pointer to this message
    t->tx_buffer = &(msg->packet);   // the packet should be in DMA capable mem
    t->rx_buffer = spi_bridge_rx_buffer;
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
            break;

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
            esp_err_t err = camera_capture(NULL, 0, NULL);
            if (err == ESP_OK) {
                ret = 0;
            }
            else ret = -1;
            break;

        case TURN_WIFI_ON:
            wifi_start();
            webserver_start();
            break;

        case TURN_WIFI_OFF:
            webserver_stop();
            wifi_stop();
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


/**
 * The SPI bridge server. It runs continuously and handles the passing of
 * messages across the bridge. Messages are queued using the spi_bridge_send_msg
 * function. The messages are handled one at a time, and well as passing back
 * response codes over the bridge.
 */
static void spi_bridge_task(void *args) {
    spi_bridge_msg_t *msg;
    esp_err_t esp_ret;
    int ret;

    spi_bridge_msg_t empty;
    memset(&empty, 0, sizeof(spi_bridge_msg_t));
    empty.packet.command = NONE;

    spi_slave_transaction_t t;

    while (true) {
        if (xQueueReceive(spi_bridge_queue, &msg, 0)) {
                /* If there is a packet in the process queue,
                 * queue it for transmission */

                ESP_LOGI(TAG, "Sending pending SPI message");

                setup_transaction(&t, msg);

                /* signal host through the handshake */
                gpio_set_level(SPI_BRIDGE_HANDSHAKE, 1);
        } else {
                /* If there isn't a message to queue, queue an empty packet */
                setup_transaction(&t, &empty);
        }

        ret = spi_slave_queue_trans(SPI2_HOST, &t, portMAX_DELAY);

        /* block, waiting for the host to make a transmission */
        spi_slave_transaction_t *received_trans;
        // need to set this up?

        ret = spi_slave_get_trans_result(SPI2_HOST, &received_trans, portMAX_DELAY);

        /* got a packet, from the host */
        gpio_set_level(SPI_BRIDGE_HANDSHAKE, 0);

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
                    (spi_bridge_msg_t *)received_trans->user;
                cb_msg->callback(cb_msg->id, r);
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


int spi_bridge_init() {
    ESP_LOGI(TAG, "Configuring the SPI Bridge");

    /* configure the SPI bus */
    spi_bus_config_t buscfg = {
        .mosi_io_num = SPI_BRIDGE_MOSI,
        .miso_io_num = SPI_BRIDGE_MISO,
        .sclk_io_num = SPI_BRIDGE_SCLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
    };

    /* configure the SPI slave interface */
    spi_slave_interface_config_t slvcfg = {
        .mode = 3,
        .spics_io_num = SPI_BRIDGE_CS,
        .queue_size = 3,
        .flags = 0,
        .post_setup_cb = NULL,
        .post_trans_cb = NULL,
    };


    int ret = spi_slave_initialize(SPI2_HOST, &buscfg, &slvcfg, SPI_DMA_CH_AUTO);
    assert(ret == ESP_OK);

    ESP_LOGI(TAG, "Configuring GPIO %i for SPI handshake", SPI_BRIDGE_HANDSHAKE);

    gpio_config_t io_conf = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = BIT64(SPI_BRIDGE_HANDSHAKE),
    };

    gpio_config(&io_conf);

    /* Enable pull-ups on SPI lines so we don't detect rogue pulses when no
     * master is connected. */
    gpio_set_pull_mode(SPI_BRIDGE_MOSI, GPIO_PULLUP_ONLY);
    gpio_set_pull_mode(SPI_BRIDGE_SCLK, GPIO_PULLUP_ONLY);
    gpio_set_pull_mode(SPI_BRIDGE_CS, GPIO_PULLUP_ONLY);

    /* create a queue to hold the pending messages */
    spi_bridge_queue = xQueueCreate(10, sizeof(spi_bridge_msg_t *));

    /* allocate the rx buffer */
    spi_bridge_rx_buffer =
        heap_caps_malloc(sizeof(protocol_packet_t), MALLOC_CAP_DMA);
    if (spi_bridge_rx_buffer == NULL) {
        ESP_LOGE(TAG, "Could not allocate rx buffer");
        return -1;
    }

    /* start the task, which acts as a server */
    xTaskCreate(spi_bridge_task, "spi_bridge_task", 2048, NULL, 10, NULL);

    return 0;
}