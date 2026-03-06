file(GLOB_RECURSE NOFRENDO_SRCS
    "*.c"
    "cpu/*.c"
    "nes/*.c"
    "mappers/*.c"
    "sndhrdw/*.c"
    "libsnss/*.c"
)

idf_component_register(
    SRCS
        ${NOFRENDO_SRCS}
    INCLUDE_DIRS
        "."
        "cpu"
        "nes"
        "mappers"
        "sndhrdw"
        "libsnss"
    REQUIRES
        freertos
        driver
        esp_common
)

# Nofrendo es codigo antiguo (año 2000) — suprimir warnings de GCC moderno
target_compile_options(${COMPONENT_LIB} PRIVATE
    -Wno-error
    -Wno-all
    -Wno-extra
    -Wno-implicit-function-declaration
    -Wno-char-subscripts
    -Wno-unused-function
    -Wno-unused-variable
    -Wno-attributes
    -fno-strict-aliasing
)
