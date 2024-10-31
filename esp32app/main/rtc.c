#include "rtc.h"
#include "esp_log.h"
#include "nvs.h"
#include "nvs_flash.h"
#include <time.h>
#include "spi_bridge.h"
#include "interboard_protocol.h"

static const char *TAG = "RTC";

/* Helper function to sync RTC with system time */
static void sync_rtc(struct tm *time) {
    struct timeval now = { .tv_sec = mktime(time) };
    settimeofday(&now, NULL);
}

/* Set the Real Time Clock time */
int rtc_set_time(struct tm *time) {
    ESP_LOGI(TAG, "Setting RTC time");
    sync_rtc(time);

    spi_bridge_send_msg(SET_TIME, time, 0, NULL);
    return 0;
}

/* Get the current time */
int rtc_get_time(struct tm *now_time) {
    time_t now;
    time(&now);
    *now_time = *localtime(&now);
    return 0;
}

/* Store time in NVS */
void store_time_nvs(const char *key, struct tm *time) {
    nvs_handle_t nvs;
    esp_err_t err = nvs_open("storage", NVS_READWRITE, &nvs);
    if (err == ESP_OK) {
        nvs_set_i32(nvs, key, mktime(time));  // Store time as seconds since epoch
        nvs_commit(nvs);
        nvs_close(nvs);
    }
}

/* Retrieve time from NVS */
void retrieve_time_nvs(const char *key, struct tm *time) {
    nvs_handle_t nvs;
    esp_err_t err = nvs_open("storage", NVS_READWRITE, &nvs);
    if (err == ESP_OK) {
        int32_t time_in_sec;
        nvs_get_i32(nvs, key, &time_in_sec);
        *time = *localtime((time_t*)&time_in_sec);  // Convert back to struct tm
        nvs_close(nvs);
    }
}

/* Set WiFi on time */
int rtc_set_wifi_on_time(struct tm *time) {
    ESP_LOGI(TAG, "Setting WiFi ON time");
    store_time_nvs("wifi_on_time", time);

    spi_bridge_send_msg(SET_WIFI_ON_TIME, time, 0, NULL);

    return 0;
}

/* Set WiFi off time */
int rtc_set_wifi_off_time(struct tm *time) {
    ESP_LOGI(TAG, "Setting WiFi OFF time");
    store_time_nvs("wifi_off_time", time);

    spi_bridge_send_msg(SET_WIFI_OFF_TIME, time, 0, NULL);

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

    spi_bridge_send_msg(SET_ARM_ON_TIME, time, 0, NULL);

    return 0;
}

/* Set camera trap armed off time */
int rtc_set_armed_off_time(struct tm *time) {
    ESP_LOGI(TAG, "Setting Armed OFF time");
    store_time_nvs("armed_off_time", time);

    spi_bridge_send_msg(SET_ARM_OFF_TIME, time, 0, NULL);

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
