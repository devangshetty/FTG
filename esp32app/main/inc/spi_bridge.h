
#include "interboard_protocol.h"

typedef struct spi_bridge_msg {
    protocol_packet_t packet;
    uint32_t id;
    void (*callback)(uint32_t id, int result);

} spi_bridge_msg_t;