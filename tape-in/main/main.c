// Sends the cassette deck's sound to the PC over the USB cable.
//
// Classic ESP32 DevKit, the preamp's output on D34 (ADC1 channel 6), resting at about half
// of 3.3 V. Wiring: ../docs/tape-wiring.html. PC side: ../tools/tape_listen.py.
//
// The ADC reads 192000 times a second; OVERSAMPLE readings are summed into one sample, so
// 32 kHz goes out. An even number: the ESP32 hands its readings over with each pair swapped.
#include <stdint.h>
#include <string.h>

#include "driver/uart.h"
#include "esp_adc/adc_continuous.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"

#define BAUD        921600
#define RATE        32000
#define OVERSAMPLE  6
#define SAMPLES     256 // in one packet, 8 ms
#define FRAME_BYTES (SAMPLES * OVERSAMPLE * SOC_ADC_DIGI_RESULT_BYTES)

// Little-endian, as tape_listen.py reads it.
typedef struct {
    char magic[4];
    uint16_t seq;
    uint16_t lost;      // frames the ADC driver had to drop since the start
    uint16_t low, high; // the lowest and highest single reading, 0-4095: shows clipping
    uint16_t sum[SAMPLES];
} packet_t;

static volatile uint16_t lost;

static bool on_overflow(adc_continuous_handle_t adc, const adc_continuous_evt_data_t *data, void *arg)
{
    lost++;
    return false;
}

static void fill(packet_t *p, const adc_digi_output_data_t *in)
{
    p->low = UINT16_MAX;
    p->high = 0;
    for (int i = 0; i < SAMPLES; i++) {
        uint16_t sum = 0;
        for (int k = 0; k < OVERSAMPLE; k++) {
            uint16_t v = in++->type1.data;
            sum += v;
            p->low = v < p->low ? v : p->low;
            p->high = v > p->high ? v : p->high;
        }
        p->sum[i] = sum;
    }
}

void app_main(void)
{
    esp_log_level_set("*", ESP_LOG_NONE);
    ESP_ERROR_CHECK(uart_driver_install(UART_NUM_0, 256, 8192, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_set_baudrate(UART_NUM_0, BAUD));

    adc_continuous_handle_t adc;
    adc_continuous_handle_cfg_t pool = {
        .max_store_buf_size = 8 * FRAME_BYTES,
        .conv_frame_size = FRAME_BYTES,
    };
    ESP_ERROR_CHECK(adc_continuous_new_handle(&pool, &adc));
    adc_digi_pattern_config_t pin = {
        .atten = ADC_ATTEN_DB_12,
        .channel = ADC_CHANNEL_6, // D34
        .unit = ADC_UNIT_1,
        .bit_width = ADC_BITWIDTH_12,
    };
    adc_continuous_config_t config = {
        .pattern_num = 1,
        .adc_pattern = &pin,
        .sample_freq_hz = RATE * OVERSAMPLE,
        .conv_mode = ADC_CONV_SINGLE_UNIT_1,
    };
    ESP_ERROR_CHECK(adc_continuous_config(adc, &config));
    adc_continuous_evt_cbs_t events = {.on_pool_ovf = on_overflow};
    ESP_ERROR_CHECK(adc_continuous_register_event_callbacks(adc, &events, NULL));
    ESP_ERROR_CHECK(adc_continuous_start(adc));

    static uint8_t in[FRAME_BYTES] __attribute__((aligned(4)));
    static packet_t out;
    memcpy(out.magic, "TAPE", sizeof out.magic);
    for (;;) {
        for (uint32_t got = 0; got < FRAME_BYTES;) {
            uint32_t n = 0;
            if (adc_continuous_read(adc, in + got, FRAME_BYTES - got, &n, 1000) == ESP_OK) {
                got += n;
            }
        }
        fill(&out, (const adc_digi_output_data_t *)in);
        out.lost = lost;
        uart_write_bytes(UART_NUM_0, &out, sizeof out);
        out.seq++;
    }
}
