// Plays sound the PC sends over the USB cable into a tape recorder's MIC socket.
//
// Classic ESP32 DevKit + PCM5102, wiring: ../docs/recorder-wiring.html (BCK D26, LCK D25,
// DIN D22). PC side: ../tools/tape_play.py.
//
// The PC sends raw mono 16-bit little-endian samples at 32 kHz. Once booted, the board
// prints READY, then one '+' for every CHUNK bytes it has played; the PC never has more
// than the receive buffer holds on the way. It is silent when nothing arrives.
#include <stdint.h>
#include <string.h>

#include "driver/gpio.h"
#include "driver/i2s_std.h"
#include "driver/uart.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"

#define RATE 32000
#define BAUD 921600
#define CHUNK 1024 // bytes, 16 ms
#define RX_BUF 32768
// Full scale of a file comes out at 2.1 V rms - 46 dB, about 10 mV: the tones recorded
// fine on the Nordmende from 0.17 to 21 mV (2026-11-29). 32-bit slots keep its 16 bits.
#define GAIN (65536 / 200)

void app_main(void)
{
    esp_log_level_set("*", ESP_LOG_NONE);
    ESP_ERROR_CHECK(uart_driver_install(UART_NUM_0, RX_BUF, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_set_baudrate(UART_NUM_0, BAUD));

    i2s_chan_handle_t tx;
    i2s_chan_config_t chan = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    chan.auto_clear_after_cb = true; // an empty buffer plays as silence
    ESP_ERROR_CHECK(i2s_new_channel(&chan, &tx, NULL));
    i2s_std_config_t std = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(RATE),
        .slot_cfg =
            I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg =
            {
                .mclk = I2S_GPIO_UNUSED,
                .bclk = GPIO_NUM_26,
                .ws = GPIO_NUM_25,
                .dout = GPIO_NUM_22,
                .din = I2S_GPIO_UNUSED,
            },
    };
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(tx, &std));
    ESP_ERROR_CHECK(i2s_channel_enable(tx));

    uart_flush_input(UART_NUM_0);
    uart_write_bytes(UART_NUM_0, "\nREADY\n", 7);

    static uint8_t in[CHUNK];
    static int32_t out[CHUNK]; // CHUNK / 2 frames
    for (;;) {
        // A whole chunk or nothing: the PC pads its last one.
        for (int got = 0; got < CHUNK;) {
            int n = uart_read_bytes(UART_NUM_0, in + got, CHUNK - got, portMAX_DELAY);
            if (n > 0) {
                got += n;
            }
        }
        for (int i = 0; i < CHUNK / 2; i++) {
            int16_t s = (int16_t)(in[2 * i] | in[2 * i + 1] << 8);
            out[2 * i] = s * GAIN; // left only: the mono MIC socket shorts the right
            out[2 * i + 1] = 0;
        }
        size_t written;
        ESP_ERROR_CHECK(i2s_channel_write(tx, out, sizeof out, &written, portMAX_DELAY));
        uart_write_bytes(UART_NUM_0, "+", 1);
    }
}
