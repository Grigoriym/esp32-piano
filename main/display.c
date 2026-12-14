#include "display.h"
#include "driver/spi_master.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include <string.h>

// The Waveshare 2inch LCD Module (ST7789VW, 240x320; Homebox: gap 0, inversion on, RGB passed its check).
// ESP32-S3 pins (docs/wiring.html), through the GPIO matrix: the S3's SPI2 IO_MUX
// pins include 12/13, shorted on one of the three boards. BL on 3V3: backlight always on.
#define SPI_HOST_ID SPI2_HOST
#define PIN_SCLK    4 // module "CLK"
#define PIN_MOSI    5 // module "DIN"
#define PIN_CS      6
#define PIN_RST     15 // module "RST"
#define PIN_DC      7
#define PCLK_HZ     (40 * 1000 * 1000)
#define PANEL_H     320
#define Y_GAP       ((PANEL_H - CANVAS_H) / 2) // the 280-row screens, centred; the rows around stay black
// 1: the picture turned 180 degrees (was right for the 1.69" with its header at the bottom;
// not yet seen on the Waveshare).
#define FLIP_180 1

#define STRIP_ROWS 20 // 9.6 KB DMA buffer
#define STRIPS     (CANVAS_H / STRIP_ROWS)

static esp_lcd_panel_handle_t s_panel;
static SemaphoreHandle_t s_sent;
static uint16_t *s_strip;
static uint32_t s_shown[STRIPS]; // hash of each strip as last sent
static bool s_shown_valid;

static bool IRAM_ATTR on_sent(esp_lcd_panel_io_handle_t io, esp_lcd_panel_io_event_data_t *edata, void *ctx)
{
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(s_sent, &woken);
    return woken == pdTRUE;
}

esp_err_t display_init(void)
{
    esp_err_t err;
    spi_bus_config_t bus = {
        .sclk_io_num = PIN_SCLK,
        .mosi_io_num = PIN_MOSI,
        .miso_io_num = -1,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = CANVAS_W * STRIP_ROWS * sizeof(uint16_t),
    };
    if ((err = spi_bus_initialize(SPI_HOST_ID, &bus, SPI_DMA_CH_AUTO)) != ESP_OK) return err;

    s_sent = xSemaphoreCreateBinary();
    s_strip = heap_caps_malloc(CANVAS_W * STRIP_ROWS * sizeof(uint16_t), MALLOC_CAP_DMA);
    if (!s_sent || !s_strip) return ESP_ERR_NO_MEM;

    esp_lcd_panel_io_spi_config_t io_cfg = {
        .cs_gpio_num = PIN_CS,
        .dc_gpio_num = PIN_DC,
        .spi_mode = 0,
        .pclk_hz = PCLK_HZ,
        .trans_queue_depth = 4,
        .on_color_trans_done = on_sent,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
    };
    esp_lcd_panel_io_handle_t io;
    if ((err = esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI_HOST_ID, &io_cfg, &io)) != ESP_OK)
        return err;

    esp_lcd_panel_dev_config_t panel_cfg = {
        .reset_gpio_num = PIN_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = 16,
    };
    if ((err = esp_lcd_new_panel_st7789(io, &panel_cfg, &s_panel)) != ESP_OK) return err;
    if ((err = esp_lcd_panel_reset(s_panel)) != ESP_OK) return err;
    if ((err = esp_lcd_panel_init(s_panel)) != ESP_OK) return err;
    if ((err = esp_lcd_panel_invert_color(s_panel, true)) != ESP_OK) return err; // IPS panels need INVON
    // Flipping both axes of the 320-row RAM keeps the 280 visible rows at
    // the same gap, 20 either side.
    if ((err = esp_lcd_panel_mirror(s_panel, FLIP_180, FLIP_180)) != ESP_OK) return err;
    // The whole panel shows: clear its RAM once, the frames then cover only the middle rows.
    memset(s_strip, 0, CANVAS_W * STRIP_ROWS * sizeof(uint16_t));
    for (int y = 0; y < PANEL_H; y += STRIP_ROWS) {
        if ((err = esp_lcd_panel_draw_bitmap(s_panel, 0, y, CANVAS_W, y + STRIP_ROWS, s_strip)) != ESP_OK)
            return err;
        xSemaphoreTake(s_sent, portMAX_DELAY);
    }
    if ((err = esp_lcd_panel_set_gap(s_panel, 0, Y_GAP)) != ESP_OK) return err;
    return esp_lcd_panel_disp_on_off(s_panel, true);
}

// FNV-1a: cheap enough to run over every strip of every frame.
static uint32_t hash(const uint16_t *px, int n)
{
    uint32_t h = 2166136261u;
    for (int i = 0; i < n; i++) {
        h = (h ^ (px[i] & 0xFF)) * 16777619u;
        h = (h ^ (px[i] >> 8)) * 16777619u;
    }
    return h;
}

esp_err_t display_frame(display_draw_fn draw, void *ctx)
{
    const int n = CANVAS_W * STRIP_ROWS;
    for (int i = 0; i < STRIPS; i++) {
        canvas_t c = {.px = s_strip, .y0 = i * STRIP_ROWS, .h = STRIP_ROWS};
        draw(&c, ctx);
        uint32_t h = hash(s_strip, n);
        if (s_shown_valid && h == s_shown[i]) continue;

        for (int k = 0; k < n; k++)
            s_strip[k] = (uint16_t)((s_strip[k] >> 8) | (s_strip[k] << 8)); // big-endian on the wire
        esp_err_t err = esp_lcd_panel_draw_bitmap(s_panel, 0, c.y0, CANVAS_W, c.y0 + STRIP_ROWS, s_strip);
        if (err != ESP_OK) {
            s_shown_valid = false; // unknown now: resend everything next time
            return err;
        }
        xSemaphoreTake(s_sent, portMAX_DELAY); // the buffer is reused for the next strip
        s_shown[i] = h;
    }
    s_shown_valid = true;
    return ESP_OK;
}
