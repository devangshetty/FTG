
#include <esp_loh.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "driver/spi_slave.h"

#include "spi_bridge.h"
#include "rtc.h"
#include "camera.h"

#include <sys/time.h>

static const char *TAG = "SPI_BRIDGE"


#define SPI_BRIDGE_HANDSHAKE    2
#define SPI_BRIDGE_MOSI         12
#define SPI_BRIDGE_MISO         13
#define SPI_BRIDGE_SCLK         15
#define SPI_BRIDGE_CS           14


static QueueHandle_t spi_bridge_queue = NULL;




spi_bridge_msg_t *spi_bridge_send_msg(uint32_t cmd, struct tm *payload,
                                     uint32_t id,
                                     void (*cb)(uint32_t id, int result)) {



    //TODO: ensure malloc is in DMA friendly space

    spi_bridge_mgt_t *msg = malloc(sizeof(spi_bridge_msg_t));
    if (msg == NULL) return NULL;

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

    xQueueSend(spi_bridge_queue, msg, NULL);

    return msg;
}



/**
 * Set up the transaction
 */
static void setup_transaction(spi_slave_transaction_t *t, spi_bridge_msg_t *msg) {
    memset(trans, 0, sizeof(trans));
    t.length = sizeof(protocol_packet_t) * 8;
    t.user = (void *) msg->id;
    t.tx_buffer = &(msg->packet)

    t.rx_buffer = malloc(sizeof(protocol_packet_t));  /// TODO: make this DMA friendly
}


/**
 * Process the packet. It takes the request packet and sets the response packet
 */
static void process_result(protocol_packet_t *request, protocol_packet_t *response) {
    
    int ret = 0;
    struct tm time;

    /* extract the set time from the packet */
    switch (request->command) {
        case SET_TIME:
        case SET_ARM_ON_TIME:
        case SET_ARM_OFF_TIME:
        case SET_WIFI_ON_TIME:
        case SET_WIFI_OFF_TIME:
          struct tm time = {
            .tm_sec = request->sec,
            .tm_min = request->min,
            .tm_hour = request->hour,
            .tm_mday = request->day,
            .tm_mon = request->month,
            .tm_year = request->year
        };
        break;
    }

    switch(request->command) {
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
            break;
    }

    memset(response, 0, sizeof(protocol_packet_t));

    if (ret == 0) {
        response->command = OK;
    }
    else {
        response->command = ERROR;
    }

    /* put the times in the response packet */
    switch (request->command) {
    case GET_TIME:
    case GET_ARM_ON_TIME:
    case GET_ARM_OFF_TIME:
    case GET_WIFI_ON_TIME:
    case GET_WIFI_OFF_TIME:
        request->sec = time.tm_sec;
        request->min = time.tm_min;
        request->hour = time.tm_hour;
        request->day = time.tm_mday;
        request->month = time.tm_mon;
        request->year = time.tm_year;

        break;
    }
}






static void spi_bridge_task(void *args) {
    spi_bridge_msg_t *msg;

    esp_err_t ret;

    /* an empty packet */
    spi_bridge_msg_t empty = {
        .packet = {
            .command = (uint32_t) NONE,
            .sec = 0,
            .min = 0,
            .hour = 0,
            .day = 0,
            .month = 0,
            .year = 0,
        },
        .id = 0,
        .callback = NULL;
    }

    spi_slave_transaction_t t;



/*
    queue packet to send,
    send request
    send empty packet
    get the response



    if queued empty packet, the packet received will be unused
    if queued request, need to send an empty packet to get the result

*/



    while(true) {

        bool request_pending = false;

        /* There need to be a packet ready to go at all times, in-case the
         * master initiates a transfer.
         */

        /* check the queue, to see if there is a message to send */
        if (xQueueReceive(spi_bridge_queue, &msg, 1 / portTICK_PERIOD_MS)) {
            ESP_LOGI(TAG, "Sending pending SPI message");

            setup_transaction(&t, &msg);

            /* use handshake to signal there is a pending request */

            // transmit

            /* response could be equest or empty */

            /* queue up an empty packet, to get the response to our request */

            // transmit

            // process the response

            // execute callback


            spi_slave_queue_trans(HSPI_HOST, &t, portMAX_DELAY);
            request_pending = true;


            /* need to signal to host to get the data */
            gpio_set_level(GPIO_HANDSHAKE, 1); // fix this

        } else {
            /* queue up an empty packet */
            setup_transaction(&t, &empty);
            ret = spi_slave_queue_trans(HSPI_HOST, &empty, portMAX_DELAY);

            // queue


        }






        // transmit
        // response could be empty, or a request
        // process the packet

        // if we sent a request send an empty packet, to get our response
        // process it
        // execute callback


        /* At this point there is a packet waiting to be sent
         * when the master does a transmit it will receive the packet */
        
        /* wait for the responses */
        spi_slave_transaction_t result
        ret = spi_slave_get_trans_result(HSPI_HOST, &result, portMAX_DELAY);

        /* turn off the handshake */
        gpio_set_level(GPIO_HANDSHAKE, 0);

        /* we now have a result, need to process it */

        protocol_packet_t response;
        protocol_packet_t *request = (protocol_packet_t *) result.rx_buffer;

        process_result(request, &response);


        // transmit a response blocking

        // if made request, execute callback


        if (request_pending) {
            /* need to send an empty packet to get our response */

            // transmit

            // process packet


        }



    }
}




WORD_ALIGNED_ATTR char sendbuf[129] = "";
WORD_ALIGNED_ATTR char recvbuf[129] = "";




int spi_bridge_init() {
    ESP_LOGI(TAG, "Configuring the SPI Bridge");

    /* configure the SPI bus */
    spi_bus_config_t buscfg = {
        .mosi_io_num = GPIO_MOSI,
        .miso_io_num = GPIO_MISO,
        .sclk_io_num = GPIO_SCLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
    }


    /* configure the SPI slave interface */
    spi_slave_interface_config_t slvcfg = {
        .mode = 3,
        .spics_io_num = GPIO_CS,
        .queue_size = 3,
        .flags = 0,
        .post_setup_cb = NULL,
        .post_trans_cb = NULL,
    };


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

    /* create a queue to hold the pending messages */
    spi_bridge_queue = xQueueCreate(10, sizeof(uint32_t));

    /* start the task, which acts as a server */
    xTaskCreate(spi_bridge_task, "spi_bridge_task", 2048, NULL, 10, NULL);

    return 0;
}