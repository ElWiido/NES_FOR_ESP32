idf_component_register(
    SRCS
        "osd.c"
        "psxcontroller.c"
        "spi_lcd.c"
        "video_audio.c"
    INCLUDE_DIRS
        "."
    REQUIRES
        nofrendo
        driver
        freertos
        esp_common
)

target_compile_options(${COMPONENT_LIB} PRIVATE
    -Wno-error
    -Wno-deprecated-declarations
    -Wno-cpp
)
