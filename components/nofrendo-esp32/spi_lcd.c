// spi_lcd.c — ST7789 driver usando el driver SPI oficial de ESP-IDF
// Basado en el proyecto blink que funciona correctamente.

#include <string.h>
#include <stdio.h>
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "spi_lcd.h"

#define PIN_NUM_MOSI  23
#define PIN_NUM_CLK   18
#define PIN_NUM_CS     5
#define PIN_NUM_DC     2
#define PIN_NUM_RST    4

#define LCD_W  320
#define LCD_H  240

#define SPI_FREQ_HZ  (20 * 1000 * 1000)

static spi_device_handle_t spi;

extern uint16_t myPalette[];

static void lcd_cmd(uint8_t cmd)
{
    gpio_set_level(PIN_NUM_DC, 0);
    spi_transaction_t t = { .length = 8, .tx_buffer = &cmd };
    spi_device_polling_transmit(spi, &t);
}

static void lcd_data(const uint8_t *d, int len)
{
    if (!len) return;
    gpio_set_level(PIN_NUM_DC, 1);
    spi_transaction_t t = { .length = len * 8, .tx_buffer = d };
    spi_device_polling_transmit(spi, &t);
}

static void lcd_u8(uint8_t d) { lcd_data(&d, 1); }

static void set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    uint8_t c[4] = { x0>>8, x0&0xFF, x1>>8, x1&0xFF };
    uint8_t r[4] = { y0>>8, y0&0xFF, y1>>8, y1&0xFF };
    lcd_cmd(0x2A); lcd_data(c, 4);
    lcd_cmd(0x2B); lcd_data(r, 4);
    lcd_cmd(0x2C);
}

void ili9341_init(void)
{
    printf("lcd spi pin mux init ...\r\n");

    spi_bus_config_t bus = {
        .mosi_io_num     = PIN_NUM_MOSI,
        .miso_io_num     = -1,
        .sclk_io_num     = PIN_NUM_CLK,
        .quadwp_io_num   = -1,
        .quadhd_io_num   = -1,
        .max_transfer_sz = LCD_W * 2 * 2,
    };
    spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO);

    printf("lcd spi signal init\r\n");

    spi_device_interface_config_t dev = {
        .clock_speed_hz = SPI_FREQ_HZ,
        .mode           = 0,
        .spics_io_num   = PIN_NUM_CS,
        .queue_size     = 7,
        .flags          = SPI_DEVICE_NO_DUMMY,
    };
    spi_bus_add_device(SPI2_HOST, &dev, &spi);

    printf("Hspi config\r\n");

    gpio_set_direction(PIN_NUM_DC,  GPIO_MODE_OUTPUT);
    gpio_set_direction(PIN_NUM_RST, GPIO_MODE_OUTPUT);

    gpio_set_level(PIN_NUM_RST, 0); vTaskDelay(pdMS_TO_TICKS(100));
    gpio_set_level(PIN_NUM_RST, 1); vTaskDelay(pdMS_TO_TICKS(100));

    lcd_cmd(0x11); vTaskDelay(pdMS_TO_TICKS(120));
    lcd_cmd(0x21);
    lcd_cmd(0x3A); lcd_u8(0x55);
    lcd_cmd(0x36); lcd_u8(0x70);
    lcd_cmd(0x13);
    lcd_cmd(0x29); vTaskDelay(pdMS_TO_TICKS(20));
}

void ili9341_write_frame(uint16_t xs, uint16_t ys, uint16_t width, uint16_t height, const uint8_t *data[])
{
    static uint8_t row_buf[LCD_W * 2];
    for (int y = 0; y < (int)height; y++) {
        if (data != NULL && data[y] != NULL) {
            for (int x = 0; x < (int)width; x++) {
                uint16_t px = myPalette[(unsigned char)data[y][x]];
                row_buf[x*2]   = px >> 8;
                row_buf[x*2+1] = px & 0xFF;
            }
        } else {
            memset(row_buf, 0, width * 2);
        }
        set_window(xs, ys + y, xs + width - 1, ys + y);
        gpio_set_level(PIN_NUM_DC, 1);
        spi_transaction_t t = { .length = width * 16, .tx_buffer = row_buf };
        spi_device_polling_transmit(spi, &t);
    }
}

void ili9341_write_line_rgb565(uint16_t xs, uint16_t ys, uint16_t w, const uint16_t *rgb565)
{
    static uint8_t tx[LCD_W * 2];
    if (w > LCD_W) w = LCD_W;
    for (int x = 0; x < (int)w; x++) {
        uint16_t px = rgb565[x];
        tx[x*2]   = px >> 8;
        tx[x*2+1] = px & 0xFF;
    }
    set_window(xs, ys, xs + w - 1, ys);
    gpio_set_level(PIN_NUM_DC, 1);
    spi_transaction_t t = { .length = w * 16, .tx_buffer = tx };
    spi_device_polling_transmit(spi, &t);
}
