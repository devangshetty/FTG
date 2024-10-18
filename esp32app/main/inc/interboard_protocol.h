#ifndef _FUZZTRAP_INTERBOARD_PROTOCOL
#define _FUZZTRAP_INTERBOARD_PROTOCOL

#include <stdint.h>

typedef enum protocol_cmd {
  SET_TIME          = 0x6A81819F,
  GET_TIME          = 0x9542426F,
  SET_ARM_ON_TIME   = 0x6524249F,
  GET_ARM_ON_TIME   = 0x9A18186F,
  SET_ARM_OFF_TIME  = 0x6C88119F,
  GET_ARM_OFF_TIME  = 0x9344226F,
  SET_WIFI_ON_TIME  = 0x6322449F,
  GET_WIFI_ON_TIME  = 0x9C11886F,  
  SET_WIFI_OFF_TIME = 0x61CCCC9E,
  GET_WIFI_OFF_TIME = 0x9233336E,
  CAPTURE_IMAGE     = 0x64C3C39E,
  TURN_WIFI_ON      = 0x983C3C6E,
  TURN_WIFI_OFF     = 0x68AAAA9E,
  OK                = 0x94A5A56E,
  ERROR             = 0x6255559E,
  NONE              = 0x915A5A6E,
} protocol_cmd_t;


typedef struct _protocol_packet {
  uint32_t command;
  uint32_t sec;
  uint32_t min;
  uint32_t hour;
  uint32_t day;
  uint32_t month;
  uint32_t year;
} protocol_packet_t;


/**
 * Send a message across the bridge and get a response
 */
int protocol_send_msg(protocol_msg_t msg, struct tm *payload, 
                      protocol_msg_t response, struct tm *response_payload);


#endif