/**/

/*
 * main.c — ESP32 NES Emulator
 *
 * Carga el ROM directamente desde la memoria flash del firmware
 * usando EMBED_FILES en CMakeLists.txt (no requiere SD ni SPIFFS).
 *
 * El archivo mario.nes debe estar en assets/mario.nes
 */

#include "freertos/FreeRTOS.h"
#include "esp_system.h"
#include "nvs_flash.h"
#include "nofrendo.h"

/* Símbolos generados automáticamente por idf_component_register EMBED_FILES */
extern const uint8_t mario_nes_start[] asm("_binary_mario_nes_start");
extern const uint8_t mario_nes_end[]   asm("_binary_mario_nes_end");

/*
 * osd_getromdata() es llamada por Nofrendo al inicio.
 * Devuelve un puntero al ROM en flash.
 */
char *osd_getromdata(void)
{
    size_t rom_size = mario_nes_end - mario_nes_start;
    printf("ROM embebida encontrada: %u bytes @ %p\n",
           (unsigned)rom_size, mario_nes_start);
    return (char *)mario_nes_start;
}

int app_main(void)
{
    printf("=== ESP32 NES Emulator ===\n");
    nvs_flash_init();
    nofrendo_main(0, NULL);
    printf("Nofrendo termino inesperadamente.\n");
    esp_restart();
    return 0;
}
