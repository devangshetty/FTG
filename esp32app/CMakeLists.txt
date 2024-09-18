cmake_minimum_required(VERSION 3.16)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(fuzz_trap_gamma_esp)


# Include the necessary components
set(COMPONENTS esp_wifi esp_http_server esp_netif esp_http_client nvs_flash freertos)
