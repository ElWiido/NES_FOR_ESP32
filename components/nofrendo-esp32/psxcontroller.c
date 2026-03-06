/*
 * Controlador personalizado para ESP32-WROOM-32U
 *
 * Hardware:
 *   Joystick X  → GPIO34 (ADC1_CH6)
 *   Joystick Y  → GPIO35 (ADC1_CH7)
 *   Botón A     → GPIO25  (activo en LOW con pull-up interno)
 *   Botón B     → GPIO26  (activo en LOW con pull-up interno)
 *
 * Retorna un word de 16 bits compatible con el formato PSX
 * (bit = 0 significa PRESIONADO, igual que el original):
 *
 *   Bit 0  → Select
 *   Bit 3  → Start
 *   Bit 4  → Arriba
 *   Bit 5  → Derecha
 *   Bit 6  → Abajo
 *   Bit 7  → Izquierda
 *   Bit 12 → Reset suave  (no usado)
 *   Bit 13 → A (botón GPIO25)
 *   Bit 14 → B (botón GPIO26)
 *   Bit 15 → Reset duro   (no usado)
 */

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/adc.h"
#include "driver/gpio.h"
#include "psxcontroller.h"

/* ── Pines ── */
#define JOY_X_CH      ADC1_CHANNEL_6   /* GPIO34 */
#define JOY_Y_CH      ADC1_CHANNEL_7   /* GPIO35 */
#define BTN_A_IO      25
#define BTN_B_IO      26
#define BUZZER_IO     27

/* ── Zona muerta del joystick (0-4095) ── */
#define JOY_CENTER    2048
#define JOY_DEAD      600

void psxcontrollerInit(void)
{
    gpio_set_direction(BUZZER_IO, GPIO_MODE_OUTPUT);
    gpio_set_level(BUZZER_IO, 0);

    /* ADC para joystick */
    adc1_config_width(ADC_WIDTH_BIT_12);
    adc1_config_channel_atten(JOY_X_CH, ADC_ATTEN_DB_11);
    adc1_config_channel_atten(JOY_Y_CH, ADC_ATTEN_DB_11);

    /* Botones con pull-up interno */
    gpio_config_t io = {
        .pin_bit_mask = (1ULL << BTN_A_IO) | (1ULL << BTN_B_IO),
        .mode         = GPIO_MODE_INPUT,
        .pull_up_en   = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };
    gpio_config(&io);

    printf("Controlador joystick+botones inicializado.\n");
    printf("  Joy X → GPIO34 | Joy Y → GPIO35\n");
    printf("  Botón A → GPIO25 | Botón B → GPIO26\n");
}

int psxReadInput(void)
{
    /*
     * Comenzamos con todos los bits en 1 (= no presionado, formato PSX).
     * Ponemos en 0 los bits correspondientes a lo que está activo.
     */
    int result = 0xFFFF;

    int x = adc1_get_raw(JOY_X_CH) - JOY_CENTER;
    int y = adc1_get_raw(JOY_Y_CH) - JOY_CENTER;

    /* Izquierda / Derecha */
    if (x < -JOY_DEAD) result &= ~(1 << 7);   /* bit 7 = Izquierda */
    if (x >  JOY_DEAD) result &= ~(1 << 5);   /* bit 5 = Derecha   */

    /* Arriba / Abajo */
    if (y < -JOY_DEAD) result &= ~(1 << 4);   /* bit 4 = Arriba    */
    if (y >  JOY_DEAD) result &= ~(1 << 6);   /* bit 6 = Abajo     */

    /* Botones (activos en LOW gracias al pull-up) */
    if (!gpio_get_level(BTN_A_IO)) result &= ~(1 << 13);  /* bit 13 = A */
    if (!gpio_get_level(BTN_B_IO)) result &= ~(1 << 3);  /* bit 3 = Start */

    if (!gpio_get_level(BTN_A_IO)) {
        result &= ~(1 << 13);
        gpio_set_level(BUZZER_IO, 1);  // buzzer ON al saltar
    } else {
        gpio_set_level(BUZZER_IO, 0);  // buzzer OFF al soltar
    }

    return result;
}
