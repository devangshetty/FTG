#include <zephyr/drivers/rtc.h>
#include <time.h>
#include <string.h>
#include <stdbool.h>


#include "rtc.h"
#include "spi_bridge.h"
#include "interboard_protocol.h"

#define RTC_NODE     DT_ALIAS(rtc1)
const struct device *const rtc_dev = DEVICE_DT_GET(RTC_NODE);

extern bool trap_armed;

struct rtc_time wifi_times[2];
struct rtc_time armed_times[2];

/* index 0: on, index 1: off */
unsigned int wifi_index = 0;
unsigned int armed_index = 0;


/** 
 * update the wifi alarms
 */
static void update_wifi() {
  if (wifi_index == 0) {
    printk("Updating Wifi alarm to ON time");
    rtc_alarm_set_time(rtc_dev, 1,
                       RTC_ALARM_TIME_MASK_HOUR | RTC_ALARM_TIME_MASK_MINUTE |
                           RTC_ALARM_TIME_MASK_SECOND,
                       &wifi_times[0]);
  } else {
    printk("Updating Wifi alarm to OFF time");
    rtc_alarm_set_time(rtc_dev, 1,
                       RTC_ALARM_TIME_MASK_HOUR | RTC_ALARM_TIME_MASK_MINUTE |
                           RTC_ALARM_TIME_MASK_SECOND,
                       &wifi_times[1]);
  }
}


/**
 * Update the armed alarms
 */
static void update_armed() {
  if (armed_index == 0) {
    printk("Updating Armed alarm to ON time");
    rtc_alarm_set_time(rtc_dev, 0, RTC_ALARM_TIME_MASK_HOUR 
                                  | RTC_ALARM_TIME_MASK_MINUTE
                                  | RTC_ALARM_TIME_MASK_SECOND,
                                      &armed_times[0]);
  }
  else {
    printk("Updating Armed alarm to OFF time");
    rtc_alarm_set_time(rtc_dev, 0,
                       RTC_ALARM_TIME_MASK_HOUR | RTC_ALARM_TIME_MASK_MINUTE |
                           RTC_ALARM_TIME_MASK_SECOND,
                       &armed_times[1]);
  }
}


/**
 * The callback to arm and disarm the trap
 */
static void armed_callback(const struct device *dev, uint16_t id, void *user_data) {
  /* determine which one triggered */
  if (armed_index == 0) {
    /* time to arm */
    printk("Arming the Trap");
    trap_armed = true;
    armed_index = 1;
  } else {
    /* time to disarm */
    printk("Disarming the Trap");
    trap_armed = false;
    armed_index = 0;
  }

  /* need to update the alarm */
  update_armed();
}


/**
 * The callback to turn the wifi on or off
 */
static void wifi_callback(const struct device *dev, uint16_t id, void *user_data) {
  /* determine which one triggered */
  if (wifi_index == 0) {
    /* time to turn on the wifi */
    spi_bridge_send_msg(TURN_WIFI_ON, NULL, 0, NULL);
    wifi_index = 1;
  } else {
    /* time to turn off the wifi */
    spi_bridge_send_msg(TURN_WIFI_OFF, NULL, 0, NULL);
    wifi_index = 0;
  }
  /* need to update the alarm */
  update_wifi();
}




/**
 * Convert from the standard struct tm to the zephyr struct rtc_time
 */
static void tm_to_rtc_time(const struct tm *tm, struct rtc_time *rtc_time) {
    memset(rtc_time, 0, sizeof(struct rtc_time));
    memcpy(rtc_time, tm, sizeof(struct tm));
}


/* Set the Real Time Clock time */
int rtc_set_time_(struct tm *time) {
  struct rtc_time rtc_tim;
  tm_to_rtc_time(time, &rtc_tim);
  return rtc_set_time(rtc_dev, &rtc_tim);
}


/* Get the current time */
int rtc_get_time_(struct tm *now_time) {
  struct rtc_time rtc_tim;
  int ret = rtc_get_time(rtc_dev, &rtc_tim);
  if (ret != 0) return ret;

  memcpy(now_time, &rtc_tim, sizeof(struct tm));
  return 0;
}







/* Set WiFi on time */
int rtc_set_wifi_on_time(struct tm *time) {
  tm_to_rtc_time(time, &wifi_times[0]);
  return 0;
}


/* Set WiFi off time */
int rtc_set_wifi_off_time(struct tm *time) {
  tm_to_rtc_time(time, &wifi_times[1]);
  return 0;
}


/* Get WiFi on/off times */
int rtc_get_wifi_times(struct tm *on_time, struct tm *off_time) {
  if (on_time != NULL)
    memcpy(on_time, &wifi_times[0], sizeof(struct tm));
  if (off_time != NULL)
    memcpy(off_time, &wifi_times[1], sizeof(struct tm));
  return 0;
}


/* Set camera trap armed on time */
int rtc_set_armed_on_time(struct tm *time) {
  tm_to_rtc_time(time, &armed_times[0]);
  return 0;
}

/* Set camera trap armed off time */
int rtc_set_armed_off_time(struct tm *time) {
  tm_to_rtc_time(time, &armed_times[1]);
  return 0;
}

/* Get camera trap armed on/off times */
int rtc_get_armed_times(struct tm *on_time, struct tm *off_time) {
  if (on_time != NULL)
    memcpy(on_time, &armed_times[0], sizeof(struct tm));
  
  if (off_time != NULL)
    memcpy(off_time, &armed_times[1], sizeof(struct tm));
  return 0;
}


/* Print time in formatted string */
void rtc_print_time(char *out, size_t out_length, const char *format) {
  time_t now;
  time(&now);
  struct tm *timeinfo = localtime(&now);
  strftime(out, out_length, format, timeinfo);
}


/**
 * Initialise the RTC
 */
void rtc_init() {
  rtc_alarm_set_callback(rtc_dev, 0, armed_callback, NULL);
  rtc_alarm_set_callback(rtc_dev, 1, wifi_callback, NULL);

  /* need to get the on off times from the bridge */
  spi_bridge_send_msg(GET_ARM_ON_TIME, NULL, 0, NULL);
  spi_bridge_send_msg(GET_ARM_OFF_TIME, NULL, 0, NULL);
  spi_bridge_send_msg(GET_WIFI_ON_TIME, NULL, 0, NULL);
  spi_bridge_send_msg(GET_WIFI_OFF_TIME, NULL, 0, NULL);

  armed_index = 1;
  update_armed();
  update_wifi();
}