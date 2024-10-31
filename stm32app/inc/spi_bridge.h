/**
 * @file spi_bridge.h
 * 
 * The functions here implement a bridge between the processors using SPI.
 * One board acts as an SPI "Slave", whilst the other is the "Master". The
 * Slave board uses a GPIO pin as a handshake. It signals high to inform the
 * Master to wake up and execute a transaction. If there is no data to send
 * a None packet is sent. The response code of the executed command is sent
 * back across the bridge in the form of OK or ERROR messages.
 */
#include <sys/time.h>
#include "interboard_protocol.h"

/**
 * A structure holding the message to be sent.
 */
typedef struct spi_bridge_msg {
    protocol_packet_t packet;       /** The actual packet to send */
    uint32_t id;                    /**< An ID that can be used distinguish packets */
    void (*callback)(uint32_t id, int result);  /**< A callback to execute once the response code of the request is received */

} spi_bridge_msg_t;



/**
 * Send a message over the SPI bridge
 * 
 * @param cmd   The command to send. See interboard_protocol.h for commands
 * @param payload   The payload to send (if required)
 * @param id    A unique ID for the message, for track for callbacks
 * @param cb    A callback that is executed with the response code, from the
 *              other side of the bridge
 * @returns 0 on success, and non-zero on error
 */
int spi_bridge_send_msg(uint32_t cmd, struct tm *payload,
                                      uint32_t id,
                                      void (*cb)(uint32_t id, int result));

/**
 * Initialise the SPI Bridge and start the server task that will co=ordinate
 * sending messages over the bridge.
 * 
 * @returns 0 on success, or a non-zero number if there was an error.
 */
int spi_bridge_init();