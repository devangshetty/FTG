idf_component_register(
    SRCS
        "fuzztrap_main.c"
        "camera.c"
        "wifi.c"
        "filesystem.c"
        "gpio.c"
        "webserver.c"
        "rtc.c"
    INCLUDE_DIRS "inc"
    EMBED_FILES "index.html"
)
