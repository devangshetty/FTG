#ifndef _FUZZTRAP_RTC
#define _FUZZTRAP_RTC

#include <sys/time.h>
#include <time.h>

/**
 * Set the Real Time Clock time. This will sunchronise across
 * the two boards. The format of the time structure is defined
 * in time.h.
 *
 * @returns 0 on success or a negative number on failure
 */
int rtc_set_time_(struct tm *time);
int rtc_get_time_(struct tm *time);

/**
 * Set the time the WiFi will turn on. This will sunchronise across
 * the two boards. The format of the time structure is defined
 * in time.h.
 *
 * @returns 0 on success or a negative number on failure
 */
int rtc_set_wifi_on_time(struct tm *time);
int rtc_set_wifi_off_time(struct tm *time);

int rtc_get_wifi_times(struct tm *on_time, struct tm *off_time);

/**
 * Set the time the camera trap will be armed. This will sunchronise across
 * the two boards. The format of the time structure is defined
 * in time.h.
 *
 * @returns 0 on success or a negative number on failure
 */
int rtc_set_armed_on_time(struct tm *time);
int rtc_set_armed_off_time(struct tm *time);

int rtc_get_armed_times(struct tm *on_time, struct tm *off_time);

/**
 * Place in out the formatted string containing the current time.
 * See strftime() for formatting options.
 *
 */
void rtc_print_time(char *out, size_t out_length, const char *format);



void rtc_init();

#endif
