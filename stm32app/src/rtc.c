#include <zephyr/drivers/rtc.h>
#include <time.h>
#include <string.h>

#include "rtc.h"

static const char *TAG = "RTC";

const struct device *const rtc_dev = DEVICE_DT_GET_ONE(rtc);

/* Helper function to sync RTC with system time */
static void sync_rtc(struct tm *time) {
  struct timeval now = {.tv_sec = mktime(time)};
  settimeofday(&now, NULL);
}




static void tm_to_rtc_time(const struct tm *tm, struct rtc_time *rtc_time) {
    memset(rtc_time, 0, sizeof(struct rtc_time));
    memcpy(rtc_time, tm, sizeof(struct tm));
}




/* Set the Real Time Clock time */
int rtc_set_time(struct tm *time) {
  struct rtc_time;
  tm_to_rtc_time(time, &rtc_time);
  return rtc_set_time(rtc_dev, &rtc_time);
}


/* Get the current time */
int rtc_get_time(struct tm *now_time) {
  struct rtc_time rtc_tim;
  int ret = rtc_get_time(rtc_dev, &rtc_tim);
  if (ret != 0) return ret;

  memcpy(now_time, &rtc_tim, sizeof(struct tm));
  return 0;
}








/* Set WiFi on time */
int rtc_set_wifi_on_time(struct tm *time) {
  struct rtc_time;
  tm_to_rtc_time(time, &rtc_time);
  return rtc_alarm_set_time(rtc_dev, 1, RTC_ALARM_TIME_MASK_SECOND |
                                        RTC_ALARM_TIME_MASK_MINUTE |
                                        RTC_ALARM_TIME_MASK_HOUR,
                                        &rtc_time );
}

/* Set WiFi off time */
int rtc_set_wifi_off_time(struct tm *time) {
  ESP_LOGI(TAG, "Setting WiFi OFF time");
  store_time_nvs("wifi_off_time", time);
  return 0;
}

/* Get WiFi on/off times */
int rtc_get_wifi_times(struct tm *on_time, struct tm *off_time) {
  retrieve_time_nvs("wifi_on_time", on_time);
  retrieve_time_nvs("wifi_off_time", off_time);
  return 0;
}

/* Set camera trap armed on time */
int rtc_set_armed_on_time(struct tm *time) {
  ESP_LOGI(TAG, "Setting Armed ON time");
  store_time_nvs("armed_on_time", time);
  return 0;
}

/* Set camera trap armed off time */
int rtc_set_armed_off_time(struct tm *time) {
  ESP_LOGI(TAG, "Setting Armed OFF time");
  store_time_nvs("armed_off_time", time);
  return 0;
}

/* Get camera trap armed on/off times */
int rtc_get_armed_times(struct tm *on_time, struct tm *off_time) {
  retrieve_time_nvs("armed_on_time", on_time);
  retrieve_time_nvs("armed_off_time", off_time);
  return 0;
}

/* Print time in formatted string */
void rtc_print_time(char *out, size_t out_length, const char *format) {
  time_t now;
  time(&now);
  struct tm *timeinfo = localtime(&now);
  strftime(out, out_length, format, timeinfo);
}
