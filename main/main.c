/*
 * esp32-piano: key matrix scanner + MIDI over WiFi (milestone 3, direction A).
 *
 * The toy's keys and buttons sit on an 8 x 8 grid of the sound chip's slot
 * lines (docs/MATRIX.md): AB0-AB7 are the rows, EF0-EF7 the columns. Toy
 * batteries out: the only voltage on the lines is the ESP32's 3.3 V.
 *
 * The 16 lines go to an MCP23017 on I2C (docs/wiring.html): AB0-AB7 on its
 * port A, EF0-EF7 on port B. Every line rests as an input with the chip's
 * pull-up. A scan pulls one AB row low at a time and reads the EF columns: a
 * column that follows it low has a pressed key or button at that crossing.
 * Lines are never driven high: a row turns into an output only with its latch
 * at 0.
 *
 * The pure parts, host-tested (tools/test.sh): matrix.c (debounce, ghosts),
 * keymap.c (names, what each key and button plays), demo.c (DEMO button),
 * looper.c (RECORD / REPLAY), rhythm.c (SELECT: drum beats), mixer.c (the five
 * pots: the metronome's volume and tempo on ADC1; on ADS1115 #2 beat, live keys, filter, reverb;
 * on #1 pluck, glide, release, tremolo), metronome.c
 * (FROG), leds.c (the LED strip), fireworks.c (the 32x8 dot matrix, shown by dots.c).
 * MIDI goes out as UDP over WiFi to tools/piano_bridge.c (main/midi_link.h).
 *
 * Output on serial (115200):
 *   DOWN  <name>   (<EFx>+<ABy>)
 *   UP    <name>
 *   GHOST? <names>  the pressed set contains a rectangle; one of them may be fake
 *   MIDI  <what>   what was sent (or "(not connected)")
 *   KNOB  CW / CCW / PRESS
 *   POT   beat|drive|keys|filter|reverb|phaser|pluck|glide|release|tremolo <level>   a pot turned (0-127; phaser on RADIO: beat tempo)
 *   BBOX  volume|tone <percent> / switch tape|radio   the boom box's own sliders and switch (volume = the master, tone = tools/tone.py)
 * Changes are reported after DEBOUNCE equal scans in a row.
 *
 * The line-pair finder that mapped the grid is in git history (233c8c3).
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "beat_edit.h"
#include "beat_line.h"
#include "beat_store.h"
#include "board.h"
#include "demo.h"
#include "dots.h"
#include "driver/i2c_master.h"
#include "encoder.h"
#include "deck.h"
#include "desk.h"
#include "fx.h"
#include "take.h"
#include "driver/gpio.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_rom_sys.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "groove.h"
#include "keymap.h"
#include "leds.h"
#include "looper.h"
#include "matrix.h"
#include "metronome.h"
#include "midi_link.h"
#include "mixer.h"
#include "rhythm.h"
#include "screen.h"
#include "ui_link.h"
#include "slider.h"
#include "stats.h"
#include "strip.h"
#include "wifi.h"

/* The MCP23017 (address 0x20: A0-A2 pulled down on the board). IOCON.BANK = 0,
 * the reset default: each A register is followed by its B twin. */
#define I2C_SDA    PIN_I2C_SDA
#define I2C_SCL    PIN_I2C_SCL
#define I2C_HZ     400000
#define MCP_ADDR   0x20
#define MCP_IODIRA 0x00 /* 1 = input */
#define MCP_IODIRB 0x01
#define MCP_IPOLA  0x02 /* 1 = reads inverted */
#define MCP_IPOLB  0x03
#define MCP_IOCON  0x0A
#define MCP_IOCON1 0x05 /* IOCON if BANK got set; with BANK 0 it is GPINTENB, 0 anyway */
#define MCP_GPPUA  0x0C /* 1 = 100k pull-up */
#define MCP_GPPUB  0x0D
#define MCP_OLATA  0x14 /* what an output drives */
#define MCP_GPIOB  0x13
/* Rows on A, columns on B. If keys come out transposed, the holes of each pair were the other way round. */
#define ROW_IODIR MCP_IODIRA
#define COL_GPIO  MCP_GPIOB
/* CD0 carries no key or button: not wired. */

/* Two ADS1115s on the same bus: #1 ADDR open (0x48), #2 ADDR on VDD (0x49). Each converts one input
 * while the next step comes round: single-shot, +-4.096 V (125 uV a count), 860 samples/s (1.2 ms). */
#define ADS_N      2
#define ADS_ADDR   0x48 /* + the board's index */
#define ADS_CONFIG 0x01
#define ADS_CONV   0x00
#define ADS_FULL   25936 /* counts at a pot's top: 3242 mV on the 3V3 rail (measured 2026-11-09) */

#define USE_WIFI        0     /* 0: MIDI over the USB cable only, radio off (the chip ran warm, 2026-12-14) */
#define USE_SCREEN      0     /* 0: no TFT on the toy, the tablet shows it all (the user, 2026-12-30) */
#define WIFI_TIMEOUT_MS 10000 /* boot waits this long, then scans anyway */
#define SETTLE_US       50    /* pull-up (100k) against the toy's wiring */
#define SCAN_PERIOD_MS  1     /* the pause after a pass; the I2C waits leave core 0 its idle time too */
#define SCAN_STALL_US   20000 /* a scan pass this late is logged */
#define POT_PERIOD_US   10000 /* the pots are read this often */
#define POT_READS       8     /* averaged per pot per read (~10 us each) */
#define ADS_PERIOD_US   2000 /* an ADS1115 step: each board moves to its next input (a pot every ~8 passes) */
#define FX_PERIOD_US    30000 /* the filter and reverb are sent at most this often */
#define LEDS_PERIOD_US  20000 /* the strip is redrawn this often (when it changed) */

/* Two pots on ADC1 (ADC2 doesn't work with WiFi on); the rest on the ADS1115s
 * (2026-11-09: D32, D34, D35 and VP are free since). */
#define ADC_POTS 2
static const struct {
    mixer_pot_t pot;
    adc_channel_t ch;
} ADC_POT[ADC_POTS] = {
    {MIXER_PHASER, ADC_CH_PHASER}, /* the bottom row's last knob */
    {MIXER_DRIVE, ADC_CH_DRIVE},   /* the bottom row's middle (the user swapped them, 2026-12-17) */
};
/* Each ADS1115's A0-A3. */
static const mixer_pot_t ADS_POT[ADS_N][4] = {
    {MIXER_PLUCK, MIXER_GLIDE, MIXER_RELEASE, MIXER_TREMOLO},
    {MIXER_BEAT, MIXER_KEYS, MIXER_FILTER, MIXER_REVERB},
};
/* The knobs' names, the same everywhere: cheat sheet, Check screen, this log (2026-12-17, the user's ask). */
static const char *const POT_NAME[MIXER_POTS] = {"beat",   "drive", "keys",  "filter",  "reverb",
                                                 "phaser", "pluck", "glide", "release", "tremolo"};

static keymap_t keymap;
static demo_t demo;
static looper_t looper;
static rhythm_t rhythm;
static beat_edit_t beat_edit; /* the keys make a beat while the TAPE/RADIO switch is on RADIO */
static groove_t groove;
static mixer_t mixer;
static metro_t metro;
static fx_t fx;
static desk_t desk;             /* the Hercules DJ desk, via the PC (desk.h) */
static decks_t decks;           /* the songs on its two decks, which the PC plays (deck.h) */
static deck_clock_t deck_clock; /* the bars they set; kept after they stop, while rhythm.lock_bpm is on */
static take_t take;             /* what the chicks play, as the looper records it */
static adc_oneshot_unit_handle_t adc;

static i2c_master_bus_handle_t i2c_bus;
static i2c_master_dev_handle_t mcp;
static i2c_master_dev_handle_t ads[ADS_N]; /* NULL: not found at boot */

/* For the Check screen: what each control did last, and whether the chips answer. */
#define CHECK_HOT_US 600000 /* a change stays yellow this long */
static bool mcp_failed;
static bool ads_failed[ADS_N];
static int box_value[2] = {-1, -1}; /* VOLUME, TONE 0..100 */
static int box_radio = -1;
static int64_t box_at[3];
static char last_press[16];
static int64_t press_at;
static const char *last_knob = "";
static int64_t knob_at;
static int64_t click_shown_at; /* VOLUME +/- pressed: the header shows the metronome's volume for a while */
#define CLICK_SHOWN_US 1500000

static esp_err_t mcp_write(uint8_t reg, uint8_t v)
{
    uint8_t buf[2] = {reg, v};
    return i2c_master_transmit(mcp, buf, sizeof(buf), 10);
}

static void mcp_init(void)
{
    i2c_master_bus_config_t bus_cfg = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = I2C_SDA,
        .scl_io_num = I2C_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_cfg, &i2c_bus));
    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = MCP_ADDR,
        .scl_speed_hz = I2C_HZ,
    };
    ESP_ERROR_CHECK(i2c_master_bus_add_device(i2c_bus, &dev_cfg, &mcp));
    /* The chip keeps its registers through an ESP32 reset, so set every one that matters, not only
     * those that differ from its power-on state (2026-12-19: after a flash all 64 read as pressed, a
     * reset didn't help, a replug did). Everything in with pull-ups first, then the row latches at 0. */
    static const uint8_t SETUP[][2] = {
        {MCP_IOCON1, 0x00}, {MCP_IOCON, 0x00}, {MCP_IODIRA, 0xFF}, {MCP_IODIRB, 0xFF}, {MCP_IPOLA, 0x00},
        {MCP_IPOLB, 0x00},  {MCP_GPPUA, 0xFF}, {MCP_GPPUB, 0xFF},  {MCP_OLATA, 0x00},
    };
    esp_err_t err = ESP_OK;
    for (size_t i = 0; i < sizeof(SETUP) / sizeof(SETUP[0]) && err == ESP_OK; i++)
        err = mcp_write(SETUP[i][0], SETUP[i][1]);
    printf("mcp23017 at 0x%02x: %s\n", MCP_ADDR, esp_err_to_name(err));
}

/* An I2C error reads as nothing pressed, so a lost chip can't hold a note. */
static void scan(grid_t g)
{
    esp_err_t err = ESP_OK;
    for (size_t r = 0; r < N_ROWS && err == ESP_OK; r++) {
        err = mcp_write(ROW_IODIR, (uint8_t)~(1u << r));
        esp_rom_delay_us(SETTLE_US);
        uint8_t reg = COL_GPIO;
        uint8_t in = 0xFF;
        if (err == ESP_OK) err = i2c_master_transmit_receive(mcp, &reg, 1, &in, 1, 10);
        g[r] = (uint8_t)~in;
    }
    if (mcp_write(ROW_IODIR, 0xFF) != ESP_OK && err == ESP_OK) err = ESP_FAIL;
    if (err != ESP_OK) {
        memset(g, 0, sizeof(grid_t));
        if (!mcp_failed) printf("mcp23017: %s, keys read as up\n", esp_err_to_name(err));
    } else if (mcp_failed) {
        printf("mcp23017: back\n");
    }
    mcp_failed = err != ESP_OK;
}

static void report(const grid_t old_g, const grid_t new_g)
{
    char name[16];
    for (size_t r = 0; r < N_ROWS; r++) {
        for (size_t c = 0; c < N_COLS; c++) {
            bool was = old_g[r] & (1u << c);
            bool is = new_g[r] & (1u << c);
            if (was == is) continue;
            keymap_name(r, c, name, sizeof(name));
            if (is) {
                printf("DOWN  %-10s (EF%u+AB%u)\n", name, (unsigned)c, (unsigned)r);
                snprintf(last_press, sizeof(last_press), "%s", name);
                press_at = esp_timer_get_time();
            } else {
                printf("UP    %s\n", name);
            }
        }
    }
    if (!matrix_has_rectangle(new_g)) return;
    printf("GHOST?");
    for (size_t r = 0; r < N_ROWS; r++) {
        for (size_t c = 0; c < N_COLS; c++) {
            if (!(new_g[r] & (1u << c))) continue;
            keymap_name(r, c, name, sizeof(name));
            printf(" [%s]", name);
        }
    }
    printf("\n");
}

/* Notes of the keys, DEMO and the loop layers (channels 1-6) go to the dot matrix. */
static void dots_midi(const uint8_t *msg, size_t len, int64_t at_us)
{
    if (len == 3 && (msg[0] & 0xf0) == 0x90 && msg[2] && (msg[0] & 0x0f) < LOOP_CH + LOOP_CHANNELS)
        dots_note(msg[1], at_us);
}

/* Every NRPN goes out whole (99, 98, 38, 6): FluidSynth forgets the generator after each data
 * entry (its nrpn_select goes back to 0), so a 38/6 alone set generator 0, the sample start
 * offset. 2026-11-09 a cache that skipped repeated 99/98 made the filter do nothing and the
 * reverb's top silence the keys (rendered). */
static void send_midi(const uint8_t *msg, size_t len, const char *what, void *ctx)
{
    if (len) {
        midi_link_send(msg, len);
        dots_midi(msg, len, esp_timer_get_time());
    }
    /* Echo's channel follows the keys' sound, volume, fader, filter, reverb and hold (fx.h). */
    if (len >= 2 && (msg[0] & 0x0f) == KEY_CH && ((msg[0] & 0xf0) == 0xb0 || (msg[0] & 0xf0) == 0xc0)) {
        uint8_t m[3] = {(uint8_t)((msg[0] & 0xf0) | FX_ECHO_CH), msg[1], len > 2 ? msg[2] : 0};
        midi_link_send(m, len);
    }
    if (what) printf("MIDI  %s%s\n", what, midi_link_connected() ? "" : " (not connected)");
}

/* Sequenced MIDI (beat, DEMO, loop), worked out MIDI_LINK_LEAD_US ahead: ctx
 * points to the time it should sound. */
static void send_at(const uint8_t *msg, size_t len, const char *what, void *ctx)
{
    if (len) {
        midi_link_send_at(msg, len, *(const int64_t *)ctx);
        dots_midi(msg, len, *(const int64_t *)ctx);
    }
    if (what) printf("MIDI  %s%s\n", what, midi_link_connected() ? "" : " (not connected)");
}

/* The beat, at pot 1's level. */
static void send_beat(const uint8_t *msg, size_t len, const char *what, void *ctx)
{
    uint8_t out[3];
    if (len == 0 || len > sizeof(out)) { /* nothing to scale */
        send_at(msg, len, what, ctx);
        return;
    }
    send_at(out, mixer_apply(msg, len, mixer.beat, out), what, ctx);
}

static void take_out(const uint8_t *msg, size_t len, const char *what, void *ctx)
{
    (void)what;
    (void)ctx;
    looper_capture(&looper, esp_timer_get_time(), msg, len, keymap.program);
}

/* What the chicks' effects send: played, and recorded as the notes they make (take.h). */
static void send_fx(const uint8_t *msg, size_t len, const char *what, void *ctx)
{
    send_midi(msg, len, what, ctx);
    take_msg(&take, msg, len, take_out, NULL);
}

/* What keymap sends: played as is (pot 3 is CC11 on the keys' channel); the keys'
 * notes go through the chicks' effects and are recorded from there. */
static void send_key(const uint8_t *msg, size_t len, const char *what, void *ctx)
{
    int64_t now = esp_timer_get_time();
    if (len == 3 && (msg[0] & 0x0f) == KEY_CH && ((msg[0] & 0xf0) == 0x90 || (msg[0] & 0xf0) == 0x80)) {
        fx_key(&fx, msg, len, now, send_fx, NULL);
        if (what) send_midi(NULL, 0, what, ctx);
        return;
    }
    send_midi(msg, len, what, ctx);
    looper_capture(&looper, now, msg, len, keymap.program); /* drums */
}

static void ads_init(void)
{
    for (int b = 0; b < ADS_N; b++) {
        esp_err_t err = i2c_master_probe(i2c_bus, ADS_ADDR + b, 10);
        i2c_device_config_t cfg = {
            .dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = ADS_ADDR + b, .scl_speed_hz = I2C_HZ};
        if (err == ESP_OK) err = i2c_master_bus_add_device(i2c_bus, &cfg, &ads[b]);
        if (err != ESP_OK) ads[b] = NULL;
        printf("ads1115 at 0x%02x: %s\n", ADS_ADDR + b, esp_err_to_name(err));
    }
}

/* Board b's input converted since its last step, as 0..MIXER_RAW; starts the next. Returns the input, -1: none. */
static int ads_step(int b, int *raw)
{
    static int ch[ADS_N] = {-1, -1}; /* converting */
    if (!ads[b]) return -1;
    int got = -1;
    esp_err_t err = ESP_OK;
    if (ch[b] >= 0) {
        uint8_t reg = ADS_CONV;
        uint8_t in[2];
        err = i2c_master_transmit_receive(ads[b], &reg, 1, in, 2, 10);
        if (err == ESP_OK) {
            int32_t v = (int16_t)((in[0] << 8) | in[1]);
            v = v < 0 ? 0 : v * MIXER_RAW / ADS_FULL;
            *raw = v > MIXER_RAW ? MIXER_RAW : (int)v;
            got = ch[b];
        }
    }
    int next = (ch[b] + 1) % 4;
    if (err == ESP_OK) {
        uint16_t c =
            (uint16_t)((1u << 15) | ((4u + (unsigned)next) << 12) | (1u << 9) | (1u << 8) | (7u << 5) | 3u);
        uint8_t w[3] = {ADS_CONFIG, (uint8_t)(c >> 8), (uint8_t)(c & 0xff)};
        err = i2c_master_transmit(ads[b], w, 3, 10);
    }
    if (err != ESP_OK && !ads_failed[b]) printf("ads1115 0x%02x: %s\n", ADS_ADDR + b, esp_err_to_name(err));
    if (err == ESP_OK && ads_failed[b]) printf("ads1115 0x%02x: back\n", ADS_ADDR + b);
    ads_failed[b] = err != ESP_OK;
    ch[b] = ads_failed[b] ? -1 : next;
    return got;
}

static void bbox_init(void);

static void pots_init(void)
{
    mixer_init(&mixer);
    ads_init();
    adc_oneshot_unit_init_cfg_t unit = {.unit_id = ADC_UNIT_1};
    if (adc_oneshot_new_unit(&unit, &adc) != ESP_OK) {
        printf("pots: no ADC\n");
        adc = NULL;
        return;
    }
    adc_oneshot_chan_cfg_t ch = {.atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_12};
    for (size_t i = 0; i < ADC_POTS; i++) adc_oneshot_config_channel(adc, ADC_POT[i].ch, &ch);
    bbox_init();
}

static bool fx_due[MIXER_POTS];

/* The boom box's own controls (docs/wiring.html), only logged until they get jobs:
 * VOLUME (the front slider) and TONE (the back one) on ADC1,
 * the TAPE/RADIO switch's lug 1 on PIN_SWITCH (pull-up; low = TAPE). VOLUME reads 100 at max,
 * TONE 100 at bass. */
#define BBOX_SWITCH PIN_SWITCH
static const struct {
    const char *name;
    adc_channel_t ch;
    bool flip; /* wired backwards: VOLUME's max end is on GND */
    int mid;   /* the reading (after flip) with the lever in the slot's middle: log-taper tracks */
} BBOX_SLIDER[2] = {{"volume", ADC_CH_VOLUME, true, 1011}, {"tone", ADC_CH_TONE, false, 3114}};

/* The ESP32's own ADC inputs, the ADC_POTS knobs and then the sliders, read on core 1 (2026-12-22: 32 readings
 * of ~50 us each held up the key scan). Each the mean of POT_READS readings, one alone is noisy; -1: none yet. */
#define ADC_INPUTS (ADC_POTS + 2)
static volatile int adc_mean[ADC_INPUTS] = {-1, -1, -1, -1};

static void adc_task(void *arg)
{
    (void)arg;
    while (true) {
        for (size_t i = 0; i < ADC_INPUTS; i++) {
            adc_channel_t ch = i < ADC_POTS ? ADC_POT[i].ch : BBOX_SLIDER[i - ADC_POTS].ch;
            int sum = 0;
            int n = 0;
            for (int r = 0; r < POT_READS; r++) {
                int raw;
                if (adc_oneshot_read(adc, ch, &raw) == ESP_OK) {
                    sum += raw;
                    n++;
                }
            }
            if (n) adc_mean[i] = sum / n;
        }
        vTaskDelay(pdMS_TO_TICKS(POT_PERIOD_US / 1000));
    }
}

static void bbox_init(void)
{
    adc_oneshot_chan_cfg_t ch = {.atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_12};
    for (size_t i = 0; adc && i < 2; i++) adc_oneshot_config_channel(adc, BBOX_SLIDER[i].ch, &ch);
    gpio_config_t sw = {
        .pin_bit_mask = 1ULL << BBOX_SWITCH, .mode = GPIO_MODE_INPUT, .pull_up_en = GPIO_PULLUP_ENABLE};
    gpio_config(&sw);
    if (xTaskCreatePinnedToCore(adc_task, "adc", 3072, NULL, 3, NULL, 1) != pdPASS) printf("pots: no task\n");
}

/* The TONE slider, for tools/tone.py's DJ filter on the PC: CC 117 on channel 16 (FluidSynth ignores
 * it), 0 = treble end (thin), 64 flat, 127 = bass end (muffled). */
#define TONE_CC 117
static int tone_level = -1;

static void send_tone(void)
{
    if (tone_level < 0) return;
    uint8_t m[3] = {0xb0 | 15, TONE_CC, (uint8_t)tone_level};
    send_midi(m, 3, NULL, NULL);
}

static void bbox_read(void)
{
    static slider_t slider[2];
    for (size_t i = 0; i < 2; i++) {
        int raw = adc_mean[ADC_POTS + i];
        if (raw < 0) continue;
        if (BBOX_SLIDER[i].flip) raw = 4095 - raw;
        int adc_raw = raw;
        if (slider_feed(&slider[i], raw, BBOX_SLIDER[i].mid)) {
            raw = slider[i].at;
            printf("BBOX  %s %d (raw %d)\n", BBOX_SLIDER[i].name, raw * 100 / 4095, adc_raw);
            box_value[i] = raw * 100 / 4095;
            box_at[i] = esp_timer_get_time();
            if (i == 0) keymap_set_volume(&keymap, raw * 127 / 4095, send_midi, NULL); /* the master */
            if (i == 1) {
                tone_level = raw * 127 / 4095;
                send_tone();
            }
        }
    }
    /* The switch: logged after 3 equal reads in a row. */
    static int shown = -1;
    static int seen = -1;
    static int same;
    int level = gpio_get_level(BBOX_SWITCH);
    same = level == seen ? same + 1 : 0;
    seen = level;
    if (same >= 2 && level != shown) {
        shown = level;
        printf("BBOX  switch %s\n", level ? "radio" : "tape");
        box_radio = level;
        mixer_radio(&mixer, level);
        box_at[2] = esp_timer_get_time();
    }
}

#define TEMPO_TURN_US 1000000 /* a knob still this long after its last turn: the next is a new turn */
static bool tempo_turned;     /* the Phaser knob on RADIO, by hand: beat_tempo() */

static void pot_reading(size_t i, int raw, int64_t now)
{
    if (!mixer_feed(&mixer, (mixer_pot_t)i, raw, now)) return;
    bool tempo = i == MIXER_PHASER && box_radio == 1;
    printf("POT   %s %u\n", tempo ? "beat tempo" : POT_NAME[i], (unsigned)mixer.pot[i]);
    if (i != MIXER_BEAT && !tempo) fx_due[i] = true;
    if (tempo) {
        /* A turn, not the first reading after boot or a one-level hop: those mustn't touch a beat. */
        int64_t turned = mixer.moved_us[MIXER_PHASER];
        tempo_turned = turned && now - turned < TEMPO_TURN_US;
    }
}

/* The ADS1115 pots: one step of one board, the boards in turn (both every pass took as long as two rows of keys). */
static void ads_read(int64_t now)
{
    static int b;
    int raw;
    int in = ads_step(b, &raw);
    if (in >= 0) pot_reading(ADS_POT[b][in], raw, now);
    b = (b + 1) % ADS_N;
}

static void pots_read(int64_t now)
{
    for (size_t i = 0; i < ADC_POTS; i++) {
        if (adc_mean[i] >= 0) pot_reading(ADC_POT[i].pot, adc_mean[i], now);
    }
    bbox_read();
    /* A PC that just said HELLO (the bridge or FluidSynth restarted) gets the effects again. */
    static bool was_connected;
    bool connected = midi_link_connected();
    if (connected && !was_connected) {
        for (size_t i = 0; i < MIXER_POTS; i++) fx_due[i] = i != MIXER_BEAT;
        mixer.shape_sent = -1; /* the pluck's envelope too */
        if (metro.on) metro_setup(send_midi, NULL);
        mixer_send_click(&mixer, send_midi, NULL);
        fx_setup(send_midi, NULL);
        fx_send_wide(&fx, send_midi, NULL);
        keymap_set_volume(&keymap, keymap.volume, send_midi, NULL); /* the slider's, or the buttons' */
        send_tone();
        uint8_t program[2] = {0xc0 | KEY_CH, keymap.program}; /* copied to Echo's channel */
        send_midi(program, 2, NULL, NULL);
        for (size_t l = 0; l < looper.n_layers; l++) mixer_send_layer_fx(&mixer, l, send_midi, NULL);
    }
    was_connected = connected;
    /* A turn sends the latest setting at most every FX_PERIOD_US: the filter is 8
     * messages a step, too many for the cable at every reading. */
    static int64_t fx_sent;
    if (now - fx_sent < FX_PERIOD_US) return;
    for (size_t i = 0; i < MIXER_POTS; i++) {
        if (!fx_due[i]) continue;
        fx_due[i] = false;
        fx_sent = now;
        mixer_send_fx(&mixer, (mixer_pot_t)i, send_midi, NULL);
        looper_pot(&looper, now, (int)i,
                   mixer_level(&mixer, (mixer_pot_t)i)); /* a layer being recorded keeps the move */
    }
}

/* The dot matrix's beat: the drum beat's, else the metronome's. */
static void dots_run(int64_t now)
{
    static int last = -1;
    int beat = -1;
    int beats = 0;
    if (rhythm.on) {
        const rhythm_style_t st = rhythm_now(&rhythm, rhythm.style);
        int step = groove_step(&groove, now);
        if (step >= 0) {
            beat = step / st.steps_per_beat;
            beats = rhythm_bar_steps(&st) / st.steps_per_beat;
        }
    } else if (metro.on && now >= metro.origin_us && metro_beat_us(&metro) > 0) {
        beat = (int)((now - metro.origin_us) / metro_beat_us(&metro) % METRO_BEATS);
        beats = METRO_BEATS;
    }
    if (beat >= 0 && beat != last) dots_beat(beat, beats);
    last = beat;
}

/* The LED strip, from the state of the beat, the loop and the pots. */
static void leds_update(int64_t now)
{
    static leds_t last;
    static bool drawn;
    leds_state_t s = {
        .now_us = now,
        .beat_step = -1,
        .layers = (int)looper_layers(&looper),
        .recording_layer = looper.state == LOOPER_RECORDING ? 0
                           : looper.dubbing                 ? (int)looper.n_layers
                                                            : -1,
        .armed = looper.state == LOOPER_ARMED,
        .loop_playing = looper.state == LOOPER_PLAYING,
        .target = (int)looper_layers(&looper) - 1,
        .muted = looper.muted,
        .pot = -1,
    };
    if (rhythm.on) {
        s.beat_step = groove_step(&groove, now);
        s.steps_per_beat = rhythm_style(rhythm.style)->steps_per_beat;
    }
    int64_t latest = 0;
    for (size_t i = 0; i < MIXER_POTS; i++) {
        if (mixer.moved_us[i] && now - mixer.moved_us[i] < LEDS_POT_SHOW_US && mixer.moved_us[i] > latest) {
            latest = mixer.moved_us[i];
            s.pot = (int)i;
        }
    }
    if (s.pot >= 0) s.level = mixer.pot[s.pot];
    leds_t c;
    leds_draw(&s, c);
    if (drawn && memcmp(c, last, sizeof(c)) == 0) return;
    memcpy(last, c, sizeof(c));
    drawn = true;
    strip_show(c);
}

static ui_screen_t screen_shown;
static int layer_cursor;       /* the Layers screen's row */
static ui_debug_t debug_stats; /* stats.c, once a second */

/* The Check screen's readings. */
static void check_state(ui_check_t *k)
{
    /* The plate's order: rows 3-4-3, each from the left (the user, 2026-12-14). */
    static const mixer_pot_t ORDER[UI_CHECK_POTS] = {MIXER_BEAT,  MIXER_KEYS,  MIXER_FILTER,  MIXER_REVERB,
                                                     MIXER_PLUCK, MIXER_GLIDE, MIXER_RELEASE, MIXER_TREMOLO,
                                                     MIXER_DRIVE, MIXER_PHASER};
    int64_t now = esp_timer_get_time();
    for (int i = 0; i < UI_CHECK_POTS; i++) {
        k->pot[i] = box_radio == 1 ? mixer.pot[ORDER[i]] : mixer_level(&mixer, ORDER[i]);
        int64_t t = mixer.changed_us[ORDER[i]];
        if (t && now - t < CHECK_HOT_US) k->pot_hot |= 1 << i;
    }
    k->box_volume = box_value[0];
    k->box_tone = box_value[1];
    k->box_radio = box_radio;
    for (int i = 0; i < 3; i++) {
        if (box_at[i] && now - box_at[i] < CHECK_HOT_US) k->box_hot |= 1 << i;
    }
    k->mcp_ok = mcp && !mcp_failed;
    for (int b = 0; b < ADS_N; b++) k->ads_ok[b] = ads[b] && !ads_failed[b];
    snprintf(k->press, sizeof(k->press), "%s", last_press);
    k->press_hot = press_at && now - press_at < CHECK_HOT_US;
    snprintf(k->knob, sizeof(k->knob), "%s", last_knob);
    k->knob_hot = knob_at && now - knob_at < CHECK_HOT_US;
    k->knob_last = knob_at > press_at;
}

static void log_beat(size_t style);

/* The beat the Beat screen shows: on RADIO the draft, which the keys change; else the one playing or the next
 * SELECT's. */
static size_t shown_beat(void)
{
    if (box_radio == 1) return RHYTHM_DRAFT;
    return rhythm.on ? rhythm.style : keymap.style;
}

/* The drum channel's kit for a beat: the draft has every drum the EDM kit has, after RESET too. */
static void send_kit(size_t style)
{
    uint8_t kit[2] = {0xc0 | DRUM_CH, style == RHYTHM_DRAFT ? EDM_KIT : keymap_kit(style)};
    send_midi(kit, 2, "drum kit", NULL);
}

/* RADIO while a beat plays: the draft plays on in its place, to be heard as it's made; back on TAPE it stays,
 * to play over, until SELECT. Under a playing loop the song's beat stays. */
static void beat_mode_play(void)
{
    if (!rhythm.on || rhythm.style == RHYTHM_DRAFT || looper.state != LOOPER_IDLE) return;
    send_kit(RHYTHM_DRAFT);
    rhythm_switch(&rhythm, RHYTHM_DRAFT);
    log_beat(RHYTHM_DRAFT);
}

/* RADIO brings the Beat screen up, TAPE the screen before it. The knob still turns to any other. */
static void beat_mode_screen(void)
{
    static int was;
    static ui_screen_t before;
    int radio = box_radio == 1;
    if (radio == was) return;
    was = radio;
    if (radio) {
        before = screen_shown;
        screen_shown = UI_SCREEN_BEAT;
        beat_mode_play();
    } else if (screen_shown == UI_SCREEN_BEAT) {
        screen_shown = before;
    }
}

/* What the Beat screen says about key 29 (the PC's list) for a while. */
static char beat_note[UI_BEAT_NOTE];
static int64_t beat_note_until;

static void beat_say(const char *text, int64_t for_us)
{
    snprintf(beat_note, sizeof(beat_note), "%s", text);
    beat_note_until = esp_timer_get_time() + for_us;
}

static bool beat_empty(const rhythm_beat_t *b)
{
    uint32_t any = 0;
    for (size_t d = 0; d < RHYTHM_DRUMS; d++) any |= b->hits[d];
    return !any;
}

static void beat_state(ui_beat_t *g)
{
    _Static_assert(UI_BEAT_DRUMS == RHYTHM_DRUMS, "a row per drum");
    size_t style = shown_beat();
    int steps = rhythm_now(&rhythm, style).steps;
    bool plays = rhythm.on && rhythm.style == style;
    int step = plays ? rhythm_step_at(&rhythm, esp_timer_get_time()) : -1;
    rhythm_beat_t b;
    rhythm_beat(&rhythm, style, &b);
    g->editing = box_radio == 1;
    g->bars = steps / 16;
    /* The bar the keys change; only looking: the one playing. */
    g->bar = g->editing || step < 0 ? beat_edit_bar(&beat_edit, &rhythm, style) : step / 16;
    g->step = step >= 0 && step / 16 == g->bar ? step % 16 : -1;
    for (size_t d = 0; d < RHYTHM_DRUMS; d++) {
        g->hits[d] = b.hits[d] >> (g->bar * 16) & 0xffff;
        g->loud[d] = b.loud[d] >> (g->bar * 16) & 0xffff;
    }
    g->drum = beat_edit.drum;
    g->own = rhythm_is_own(&rhythm, style);
    /* Copied with their zeros: screen.c compares the whole grid. */
    _Static_assert(sizeof(g->name) >= RHYTHM_NAME, "a beat's name fits");
    g->named = g->own && b.name[0];
    strncpy(g->name, g->named ? b.name : rhythm_title(style), sizeof(g->name) - 1);
    if (style == RHYTHM_DRAFT) g->named = 1; /* "New beat", not "My New beat" */
    if (beat_note_until > esp_timer_get_time()) {
        strncpy(g->note, beat_note, sizeof(g->note) - 1);
    } else if (g->editing && rhythm.on && !plays) { /* a song's beat plays, not this one */
        strncpy(g->note, "SELECT twice: hear it", sizeof(g->note) - 1);
    } else if (g->editing && beat_empty(&b)) {
        snprintf(g->note, sizeof(g->note), "key 31: copy %s", keymap_button_name(keymap.style));
    }
}

/* What the screen's header says about a deck for a while. */
#define DECK_NOTE_US 3000000
static char deck_note[UI_DECK_NOTE];
static int64_t deck_note_until;

/* What the screen shows, from the state of every part. */
static void show(const matrix_t *m)
{
    static const ui_loop_t LOOP[] = {
        [LOOPER_ARMED] = UI_LOOP_WAITING,
        [LOOPER_RECORDING] = UI_LOOP_RECORDING,
        [LOOPER_PLAYING] = UI_LOOP_PLAYING,
    };
    const int beat_bpm = rhythm.on ? rhythm_now(&rhythm, rhythm.style).bpm : 0;
    ui_state_t s;
    memset(&s, 0, sizeof(s));
    s.pc = midi_link_connected();
    s.demo = demo.on;
    s.button = keymap_button_name(keymap.style);
    s.sound = keymap_program_name(keymap.program);
    s.volume = keymap.volume;
    s.octave = keymap.octave;
    s.beat = !rhythm.on                             ? NULL
             : rhythm_is_own(&rhythm, rhythm.style) ? "My beat"
                                                    : rhythm_title(rhythm.style);
    s.beat_bpm = beat_bpm;
    s.metro_on = metro.on;
    s.metro_bpm = rhythm.on ? beat_bpm : metro.bpm > 0 ? metro.bpm : 120;
    s.metro_vol_on = click_shown_at && esp_timer_get_time() - click_shown_at < CLICK_SHOWN_US;
    s.metro_vol = mixer.click * 100 / 127;
    s.metro_flash = metro_flash(&metro, esp_timer_get_time());
    s.screen = screen_shown;
    s.dbg = debug_stats;
    for (int d = 0; d < DECKS; d++) s.deck[d] = (int)deck_show(&decks, d, esp_timer_get_time());
    if (deck_note_until > esp_timer_get_time()) strncpy(s.deck_note, deck_note, sizeof(s.deck_note) - 1);
    for (size_t k = 0; k < FX_COUNT; k++) {
        if (fx.on[k]) s.fx |= (uint8_t)(1u << k);
    }
    for (size_t r = 0; r < 4; r++) {
        s.keys |= (uint32_t)m->sent[r] << (8 * r);
        s.held |= (uint32_t)(m->stable[r] & ~m->sent[r]) << (8 * r);
    }
    for (size_t k = 0; k < UI_KEYS; k++) {
        if (s.keys & (1ul << k)) s.notes[k] = keymap.key_note[k];
    }
    s.loop = looper.dubbing                ? UI_LOOP_ADDING
             : looper.state != LOOPER_IDLE ? LOOP[looper.state]
             : looper.length_us            ? UI_LOOP_STOPPED
                                           : UI_LOOP_EMPTY;
    s.loop_layers = (int)looper_layers(&looper);
    if (layer_cursor >= (int)looper.n_layers)
        layer_cursor = looper.n_layers ? (int)looper.n_layers - 1 : 0; /* undone */
    s.layer_cursor = layer_cursor;
    s.layer_muted = looper.muted;
    s.layer_pending = looper.mute_flip;
    for (int i = 0; i < s.loop_layers && i < 4; i++) {
        /* The layer being added takes the keys' sound when its first note comes. */
        s.layer_sound[i] = keymap_program_name(
            i < (int)looper.n_layers || looper.dub_events ? looper.program[i] : keymap.program);
    }
    check_state(&s.check);
    beat_mode_screen();
    s.screen = screen_shown;
    beat_state(&s.grid);                   /* on every page: the tablet shows it always (ui_link.c) */
    if (screen_shown == UI_SCREEN_SCOPE) { /* the wave from the PC (tools/scope.py) */
        static uint32_t last_frame;
        static int64_t last_at;
        _Static_assert(UI_SCOPE_N == MIDI_LINK_SCOPE_N, "the Scope screen draws one column a point");
        s.scope_frame = midi_link_scope(s.scope);
        int64_t t = esp_timer_get_time();
        if (s.scope_frame != last_frame) {
            last_frame = s.scope_frame;
            last_at = t;
        }
        s.scope_live = last_at && t - last_at < 1000000;
    }
    screen_set(&s);
}

/* Marks for tools/loop_check.py on channel 16 (FluidSynth ignores these CCs): what the
 * looper did, sent at once like the keys, and each pass's start, at its own time. */
#define MARK_STATUS  (0xb0 | 15)
#define MARK_TAKE_CC 118
#define MARK_PASS_CC 119
enum { MARK_ARMED = 1, MARK_CLOSED, MARK_DUB, MARK_DUB_CLOSED, MARK_STOPPED, MARK_DROPPED };

typedef struct {
    looper_state_t state;
    bool dubbing;
    size_t layers;
} loop_snap_t;

static loop_snap_t loop_snap(void)
{
    return (loop_snap_t){looper.state, looper.dubbing, looper.n_layers};
}

static void mark(uint8_t cc, uint8_t value, const int64_t *at)
{
    uint8_t m[3] = {MARK_STATUS, cc, value};
    if (at) {
        int64_t when = *at;
        send_at(m, 3, NULL, &when);
    } else {
        send_midi(m, 3, NULL, NULL);
    }
}

/* A take mark: what happened * 8 + the layers in the loop after it. */
static void take_mark(int what)
{
    mark(MARK_TAKE_CC, (uint8_t)(what * 8 + (int)looper.n_layers), NULL);
}

/* What changed in the looper since was: each step as a mark. */
static void loop_marks(loop_snap_t was)
{
    loop_snap_t now = loop_snap();
    bool taking = was.state == LOOPER_ARMED || was.state == LOOPER_RECORDING;
    if ((was.dubbing && !now.dubbing && now.layers == was.layers) || now.layers < was.layers
        || (taking && now.state == LOOPER_IDLE))
        take_mark(MARK_DROPPED); /* first: RECORD on a stopped loop forgets it, then arms */
    if (now.state == LOOPER_ARMED && was.state != LOOPER_ARMED) take_mark(MARK_ARMED);
    if (taking && now.state == LOOPER_PLAYING) take_mark(MARK_CLOSED);
    if (!was.dubbing && now.dubbing) take_mark(MARK_DUB);
    if (was.dubbing && !now.dubbing && now.layers > was.layers) take_mark(MARK_DUB_CLOSED);
    if (was.state == LOOPER_PLAYING && now.state == LOOPER_IDLE && now.layers) take_mark(MARK_STOPPED);
}

/* A pass that starts now or later gets its mark at its own time (a pass already under
 * way when the loop closed has none: it would come late). */
static void pass_mark(int64_t now, int64_t ahead)
{
    static int64_t marked;
    if (looper.state != LOOPER_PLAYING || looper.start_us == marked || ahead < looper.start_us) return;
    marked = looper.start_us;
    if (marked >= now) mark(MARK_PASS_CC, (uint8_t)looper.n_layers, &marked);
}

/* A beat in the log, for saving a song (tools/save_song.py): a line per drum when it's the user's own. */
static void log_beat(size_t style)
{
    const char *name = rhythm_style(style)->name;
    if (!rhythm_is_own(&rhythm, style)) {
        printf("BEAT  %s the toy's\n", name);
        return;
    }
    rhythm_beat_t b;
    rhythm_beat(&rhythm, style, &b);
    printf("BEAT  %s own from %s\n", name, rhythm_style(b.from)->name);
    for (size_t d = 0; d < RHYTHM_DRUMS; d++) {
        if (!b.hits[d]) continue;
        char row[33];
        size_t steps = b.steps;
        for (size_t i = 0; i < steps; i++) row[i] = b.loud[d] >> i & 1 ? 'X' : b.hits[d] >> i & 1 ? 'x' : '.';
        row[steps] = 0;
        printf("BEAT  %s %s %s\n", name, rhythm_drum_name(d), row);
    }
}

/* Changed beats are saved (and logged) once the keys have been quiet this long: a flash write
 * stops both cores for some milliseconds. */
#define BEAT_SAVE_US 2000000
static uint16_t beats_unsaved; /* bit per style and the draft */
static int64_t beat_changed_at;

/* The PC's list of beats (docs/beats.html, tools/beats.py reads the log): "OWN   y|n <beat_line.h>" is what a
 * style button has (y: the user's own), told at link-up, on a change and when the PC asks. */
static uint16_t beats_untold; /* bit per style and the draft */
#define BEATS_ALL ((1u << RHYTHM_BEATS) - 1)
static int64_t keep_asked; /* key 29 waits for the PC's answer since; 0: no */
#define KEEP_WAIT_US 3000000
#define BEAT_NOTE_US 4000000

static void beat_changed(size_t style, int64_t now)
{
    beats_unsaved |= (uint16_t)(1u << style);
    beats_untold |= (uint16_t)(1u << style);
    beat_changed_at = now;
}

static void beat_tell(const char *what, size_t style)
{
    char line[BEAT_LINE_MAX];
    rhythm_beat_t b;
    rhythm_beat(&rhythm, style, &b);
    beat_line_write(line, style, &b);
    printf("%s %s\n", what, line);
}

/* The metronome's own tempo (no beat plays) is the beat's that SELECT would start; its knob became the Phaser
 * (the user, 2026-12-20). A loop keeps the tempo it was recorded at. */
static void metro_follow(void)
{
    if (!rhythm.on && (looper.state != LOOPER_IDLE || looper.n_layers > 0)) return;
    metro_set_bpm(&metro, rhythm_now(&rhythm, rhythm.on ? rhythm.style : shown_beat()).bpm);
}

/* On RADIO the Phaser knob is the tempo of the beat being made (the user, 2026-12-20). Not under a
 * playing loop: its length is fixed, the beat would run away from it. */
static void beat_tempo(int64_t now)
{
    static int64_t last;
    static size_t last_style;
    if (!tempo_turned) return;
    tempo_turned = false;
    if (box_radio != 1) return;
    if (rhythm.lock_bpm) {
        beat_say("tempo: the deck's", BEAT_NOTE_US);
        return;
    }
    if (looper.state == LOOPER_PLAYING || looper.state == LOOPER_RECORDING) {
        beat_say("tempo: stop the loop", BEAT_NOTE_US);
        return;
    }
    rhythm.loop_bpm = 0; /* the loop it was started under has stopped: the knob's again */
    size_t style = shown_beat();
    bool again = last && now - last < TEMPO_TURN_US && style == last_style;
    last = now;
    last_style = style;
    if (beat_edit_tempo(&beat_edit, &rhythm, style, metro_bpm_for(mixer.pot[MIXER_PHASER]), again)) {
        beats_unsaved |= (uint16_t)(1u << style); /* the PC hears of it once it's saved, not at every step */
        beat_changed_at = now;
    }
    char text[UI_BEAT_NOTE];
    snprintf(text, sizeof(text), "tempo %d bpm", rhythm_now(&rhythm, style).bpm);
    beat_say(text, BEAT_NOTE_US / 2);
}

/* Key 29: the PC puts the beat in the list and answers "KEPT <what to show>". */
static void beat_keep(size_t style, int64_t now)
{
    rhythm_beat_t b;
    rhythm_beat(&rhythm, style, &b);
    if (beat_empty(&b)) {
        beat_say("empty: not saved", BEAT_NOTE_US);
        return;
    }
    if (!midi_link_connected()) {
        beat_say("not saved: PC off", BEAT_NOTE_US);
        return;
    }
    beat_tell("KEEP ", style);
    keep_asked = now;
    beat_say("saving...", BEAT_NOTE_US);
}

/* What the PC's list sent, and what it should know: one thing told a pass. */
static void beats_link(int64_t now)
{
    static bool was;
    bool connected = midi_link_connected();
    if (connected && !was) beats_untold = BEATS_ALL;
    was = connected;
    char line[MIDI_LINK_LINE];
    while (midi_link_beat(line)) {
        size_t style;
        rhythm_beat_t b;
        if (strncmp(line, "KEPT ", 5) == 0) {
            keep_asked = 0;
            beat_say(line + 5, BEAT_NOTE_US);
            continue;
        }
        if (strcmp(line, "BEAT ?") == 0) {
            beats_untold = BEATS_ALL;
            continue;
        }
        beat_line_t got = beat_line_read(line + 5, &style, &b);
        if (got == BEAT_LINE_BAD) {
            printf("beats: a garbled line from the PC\n");
            continue;
        }
        const rhythm_beat_t *put = got == BEAT_LINE_BEAT ? &b : NULL;
        if (style == RHYTHM_DRAFT) {
            beat_edit_put(&beat_edit, &rhythm, style, put);
        } else {
            rhythm_set_own(&rhythm, style, put); /* the undo key is the draft's; the page has its own */
        }
        beat_changed(style, now);
    }
    if (keep_asked && now - keep_asked > KEEP_WAIT_US) {
        keep_asked = 0;
        beat_say("not saved: no answer", BEAT_NOTE_US);
    }
    for (size_t i = 0; connected && i < RHYTHM_BEATS; i++) {
        if (!(beats_untold & (1u << i))) continue;
        beats_untold &= (uint16_t)~(1u << i);
        beat_tell(rhythm_is_own(&rhythm, i) ? "OWN   y" : "OWN   n", i);
        return;
    }
}

static void beats_save(int64_t now)
{
    if (!beats_unsaved || now - beat_changed_at < BEAT_SAVE_US) return;
    for (size_t i = 0; i < RHYTHM_BEATS; i++) {
        if (!(beats_unsaved & (1u << i))) continue;
        beats_unsaved &= (uint16_t)~(1u << i);
        beats_untold |= (uint16_t)(1u << i);
        log_beat(i);
        beat_store_save(&rhythm, i);
        return; /* one a pass */
    }
}

/* A picked drum, heard once at the Beat knob's level; not recorded. */
static void play_drum(int drum)
{
    if (!rhythm.on) { /* after RESET the drum channel has another kit until SELECT */
        send_kit(RHYTHM_DRAFT);
    }
    uint8_t note = rhythm_drum_note((size_t)drum);
    const uint8_t on[3] = {0x90 | DRUM_CH, note, VELOCITY};
    const uint8_t off[3] = {0x80 | DRUM_CH, note, 0};
    uint8_t out[3];
    send_midi(out, mixer_apply(on, 3, mixer.beat, out), NULL, NULL);
    send_midi(off, 3, NULL, NULL); /* the kit's drums play out after it */
}

/* The 32 keys while the switch is on RADIO: they make the beat instead of notes. False: a key for
 * keymap (TAPE, or a note held since before the switch moved). */
static bool beat_key(size_t key, bool down, int64_t now)
{
    static uint32_t taken; /* bit per key: its press went to the beat, so its release does too */
    uint32_t bit = 1ul << key;
    if (!down) {
        bool mine = taken & bit;
        taken &= ~bit;
        return mine;
    }
    if (box_radio != 1) return false;
    taken |= bit;
    size_t style = shown_beat();
    beat_edit.button = keymap.style;
    switch (beat_edit_key(&beat_edit, &rhythm, style, key)) {
        case BEAT_EDIT_PICKED: play_drum(beat_edit.drum); break;
        case BEAT_EDIT_CHANGED: beat_changed(style, now); break;
        case BEAT_EDIT_KEEP: beat_keep(style, now); break;
        case BEAT_EDIT_BAR:
        case BEAT_EDIT_NONE: break;
    }
    return true;
}

static void on_cell(size_t r, size_t c, bool down, void *ctx)
{
    int64_t now = esp_timer_get_time();
    if (r < 4 && beat_key(r * N_COLS + c, down, now)) return;
    /* What the sequencers send from here (their note offs on a stop) goes after
     * what they already sent ahead, so it can't arrive before a note on. */
    int64_t at = now + MIDI_LINK_LEAD_US;
    keymap.beat_on = rhythm.on;
    loop_snap_t was = loop_snap();
    switch (keymap_event(&keymap, r, c, down, send_key, NULL)) {
        case KEYMAP_DEMO: demo_toggle(&demo, now, send_at, &at); break;
        case KEYMAP_RECORD: looper_record(&looper, now, send_at, &at); break;
        case KEYMAP_REPLAY: looper_replay(&looper, now, send_at, &at); break;
        case KEYMAP_SELECT:
            if (!rhythm.on) { /* the last style's kit: a style button doesn't send it while a beat plays */
                send_kit(shown_beat());
                rhythm.loop_bpm = (uint8_t)looper_bpm(&looper);
            }
            rhythm_toggle(&rhythm, shown_beat(), now, send_at, &at);
            if (rhythm.lock_bpm) {
                rhythm_align(&rhythm, deck_clock.origin_us, deck_clock.bar_us, at);
            } else if (rhythm.loop_bpm) {
                rhythm_align_bar(&rhythm, looper.start_us, looper.bar_us, at);
            }
            if (rhythm.on) log_beat(rhythm.style);
            break;
        case KEYMAP_STYLE: break; /* the keys' sound only: a playing beat stays as it is */
        case KEYMAP_UNDO: looper_undo(&looper, send_at, &at); break;
        case KEYMAP_METRO_LOUDER: /* VOLUME + */
            mixer_click_step(&mixer, 1, send_midi, NULL);
            click_shown_at = now;
            break;
        case KEYMAP_METRO_QUIETER: /* VOLUME - */
            mixer_click_step(&mixer, -1, send_midi, NULL);
            click_shown_at = now;
            break;
        case KEYMAP_METRO:
            metro_toggle(&metro, at, send_at, &metro.due_us);
            /* On a playing loop: its bars from the loop's start, not from the press. */
            if (metro.on && looper.state == LOOPER_PLAYING) metro_align(&metro, looper.start_us, at);
            if (metro.on) mixer_send_click(&mixer, send_midi, NULL);
            break;
        case KEYMAP_FX: fx_button(&fx, (fx_kind_t)keymap.fx, keymap.fx_down, now, send_fx, NULL); break;
        case KEYMAP_RESET:
            if (box_value[0] >= 0) keymap_set_volume(&keymap, box_value[0] * 127 / 100, send_midi, NULL);
            fx_reset(&fx, send_fx, NULL);
            take_init(&take);
            if (demo.on) demo_toggle(&demo, now, send_at, &at);
            if (rhythm.on) rhythm_toggle(&rhythm, keymap.style, now, send_at, &at);
            looper_clear(&looper, send_at, &at);
            break;
        case KEYMAP_NONE: break;
    }
    loop_marks(was);
}

/* A toy button, as if pressed and let go: the desk's REPLAY, undo, beat and metronome do
 * exactly what the piano's own buttons do. */
static void press(size_t r, size_t c)
{
    on_cell(r, c, true, NULL);
    on_cell(r, c, false, NULL);
}

static void send_bend(int bend)
{
    int v = bend + 8192;
    uint8_t m[3] = {0xe0 | KEY_CH, (uint8_t)(v & 0x7f), (uint8_t)(v >> 7)};
    send_midi(m, 3, NULL, NULL);
}

static void deck_say(int deck, const char *text)
{
    snprintf(deck_note, sizeof(deck_note), "%c: %s", 'A' + deck, text);
    deck_note_until = esp_timer_get_time() + DECK_NOTE_US;
    printf("DESK  deck %s\n", deck_note);
}

static void deck_order(const deck_line_t *d)
{
    char line[DECK_LINE_MAX];
    deck_line_write(line, d);
    printf("%s\n", line); /* the bridge reads it off the log (tools/piano_bridge.c) */
}

/* The playing loop as a song for a deck: how long (a two-bar beat needs an even number of bars) and its
 * bar. False: not a whole number of the beat's bars. */
static bool loop_song(int64_t *len, int64_t *bar)
{
    int64_t grid = looper.grid_bar_us;
    int64_t bars = grid ? (looper.length_us + grid / 2) / grid : 0;
    if (!bars || llabs(bars * grid - (int64_t)looper.length_us) > grid / 64) return false;
    *bar = looper.length_us / bars;
    *len = looper.length_us;
    if (rhythm.on && bars % 2) {
        rhythm_style_t s = rhythm_now(&rhythm, rhythm.style);
        if (s.steps > rhythm_bar_steps(&s)) *len *= 2;
    }
    return true;
}

static int64_t loop_changed_us; /* the last change of what loops, on the sequencers' time */

static void loop_watch(int64_t ahead)
{
    static struct {
        looper_state_t state;
        size_t layers, style;
        uint32_t length_us;
        uint8_t muted;
        bool beat;
    } was;
    if (was.state == looper.state && was.layers == looper.n_layers && was.length_us == looper.length_us
        && was.muted == looper.muted && was.beat == rhythm.on && was.style == rhythm.style)
        return;
    was.state = looper.state;
    was.layers = looper.n_layers;
    was.length_us = looper.length_us;
    was.muted = looper.muted;
    was.beat = rhythm.on;
    was.style = rhythm.style;
    loop_changed_us = ahead;
}

/* Load A / Load B: the playing loop goes to the deck at a bar line. */
static void deck_ask(int deck, int64_t ahead)
{
    int64_t len;
    int64_t bar;
    if (looper.dubbing || looper.state == LOOPER_RECORDING) {
        deck_say(deck, "close the layer first");
    } else if (looper.state != LOOPER_PLAYING) {
        deck_say(deck, "no loop playing");
    } else if (!looper.grid_bar_us) {
        deck_say(deck, "start the beat first");
    } else if (!loop_song(&len, &bar)) {
        deck_say(deck, "loop not in bars");
    } else {
        decks.loading = -1;
        deck_load(&decks, deck, looper.start_us, len, bar, loop_changed_us, ahead);
        deck_say(deck, "loading");
    }
}

/* The bar line has come: up to it the toy plays, from it the deck. The looper and the beat are free for the
 * next song; a layer begun meanwhile is the next song's first. */
static void deck_hand_over(void)
{
    int deck = decks.loading;
    int64_t at = decks.load_us;
    int64_t len;
    int64_t bar;
    if (!loop_song(&len, &bar)) {
        decks.loading = -1;
        deck_say(deck, "not loaded");
        return;
    }
    looper_tick(&looper, at - 1, send_at, &looper.due_us);
    int64_t due = rhythm.next_us;
    rhythm_tick(&rhythm, at - 1, send_beat, &due);
    int bpm = rhythm.on         ? rhythm_now(&rhythm, rhythm.style).bpm
              : rhythm.lock_bpm ? rhythm.lock_bpm
                                : metro.bpm;
    bool next = looper.dubbing;
    loop_snap_t was = loop_snap();
    if (rhythm.on) rhythm_toggle(&rhythm, rhythm.style, at, send_at, &at);
    looper_clear(&looper, send_at, &at);
    if (next) looper_record(&looper, at, send_at, &at);
    loop_marks(was);
    deck_line_t order;
    deck_loaded(&decks, len, bar, bpm, &order);
    deck_order(&order);
    deck_say(deck, "playing");
}

static void deck_toggle(int deck, int64_t ahead)
{
    deck_clock_t toy = {.origin_us = looper.grid_origin_us,
                        .bar_us = looper.grid_bar_us,
                        .bpm = rhythm.on ? rhythm_now(&rhythm, rhythm.style).bpm : metro.bpm};
    deck_line_t order;
    if (!deck_play(&decks, deck, &toy, ahead, &order)) {
        if (!decks.slot[deck].loaded) deck_say(deck, "nothing on it");
        return;
    }
    deck_order(&order);
    deck_say(deck, order.what == 'P' ? "playing" : "stops");
}

/* The decks' part of a scan pass, before the sequencers run. */
static void decks_run(int64_t now, int64_t ahead)
{
    loop_watch(ahead);
    if (decks.loading >= 0) {
        int64_t len;
        int64_t bar;
        if (looper.state != LOOPER_PLAYING || !loop_song(&len, &bar)) {
            int deck = decks.loading;
            decks.loading = -1;
            deck_say(deck, "not loaded");
        } else {
            deck_load(&decks, decks.loading, looper.start_us, len, bar, loop_changed_us, ahead);
            if (ahead >= decks.load_us) deck_hand_over();
        }
    }
    /* The tempo stays the deck's while one plays, and after it as long as something made to it is there. */
    if (decks_clock(&decks, now, &deck_clock)) {
        rhythm.lock_bpm = (uint8_t)deck_clock.bpm;
    } else if (!rhythm.on && !metro.on && looper.state == LOOPER_IDLE && !looper.length_us) {
        rhythm.lock_bpm = 0;
    }
    static int64_t next_clock;
    if (now < next_clock || (!decks.slot[0].loaded && !decks.slot[1].loaded)) return;
    next_clock = now + 1000000;
    mark(DECK_CC_CLOCK, 0, NULL);
}

/* The bar lines everything keeps to: the beat's, else a deck's, else the metronome's. */
static void grids_update(void)
{
    if (rhythm.on) {
        const rhythm_style_t beat = rhythm_now(&rhythm, rhythm.style);
        int64_t step = rhythm_step_us(&beat);
        int64_t origin = rhythm.next_us - (int64_t)rhythm.step * step;
        looper_set_grid(&looper, origin, (int64_t)rhythm_bar_steps(&beat) * step);
        groove_set_grid(&groove, origin, step, rhythm_bar_steps(&beat));
        fx_set_grid(&fx, origin, step);
    } else if (rhythm.lock_bpm) {
        metro.origin_us = deck_clock.origin_us;
        looper_set_grid(&looper, deck_clock.origin_us, deck_clock.bar_us);
        groove_set_grid(&groove, deck_clock.origin_us, deck_clock.bar_us / 16, 16);
        fx_set_grid(&fx, deck_clock.origin_us, deck_clock.bar_us / 16);
    } else {
        /* The metronome's bars, if it clicks (the user heard a loop drift off it, 2026-11-06). */
        looper_set_grid(&looper, metro.origin_us, metro.on ? METRO_BEATS * metro_beat_us(&metro) : 0);
        groove_set_grid(&groove, 0, 0, 0);
        fx_set_grid(&fx, metro.origin_us, metro_beat_us(&metro) / 4); /* the metronome's tempo, on or off */
    }
}

/* The metronome's clicks on those bars. */
static void clicks_run(int64_t ahead)
{
    int64_t origin = metro.origin_us;
    int64_t beat = metro_beat_us(&metro);
    int beats = METRO_BEATS;
    if (rhythm.on) {
        const rhythm_style_t st = rhythm_now(&rhythm, rhythm.style);
        int64_t step = rhythm_step_us(&st);
        origin = rhythm.next_us - (int64_t)rhythm.step * step;
        beat = step * st.steps_per_beat;
        beats = rhythm_bar_steps(&st) / st.steps_per_beat;
    } else if (rhythm.lock_bpm) {
        origin = deck_clock.origin_us;
        beat = deck_clock.bar_us / METRO_BEATS;
    }
    metro_tick(&metro, ahead, origin, beat, beats, send_at, &metro.due_us);
}

/* The desk's messages that came down the cable since the last pass. */
static void desk_poll(int64_t now)
{
    uint8_t m[3];
    while (midi_link_desk(m)) {
        desk_action_t a = desk_event(&desk, m, now);
        int64_t at = now + MIDI_LINK_LEAD_US;
        switch (a.kind) {
            case DESK_MUTE:
                printf("DESK  mute layer %d\n", a.layer + 1);
                if ((size_t)a.layer < looper.n_layers)
                    looper_mute(&looper, (size_t)a.layer, at, send_at, &at);
                break;
            case DESK_LOAD: deck_ask(a.deck, at); break;
            case DESK_PLAY: deck_toggle(a.deck, at); break;
            case DESK_REPLAY:
                printf("DESK  REPLAY\n");
                press(5, 6);
                break;
            case DESK_UNDO:
                printf("DESK  undo\n");
                press(7, 3);
                break;
            case DESK_BEAT:
                printf("DESK  beat\n");
                press(7, 4);
                break;
            case DESK_METRO:
                printf("DESK  metronome\n");
                press(7, 1);
                break;
            case DESK_BEND: send_bend(desk.bend); break;
            case DESK_NONE: break;
        }
    }
    if (desk_bend_release(&desk, now)) send_bend(0);
}

/* What a layer just added was played with, for saving a song (tools/save_song.py reads it with the
 * "layer N keeps ..." line): its sound, the octave and the chicks on. */
static void log_layer(size_t layer)
{
    char chicks[64] = "";
    for (int i = 0; i < FX_COUNT; i++) {
        if (!fx.on[i]) continue;
        size_t n = strlen(chicks);
        snprintf(chicks + n, sizeof(chicks) - n, "%s%s", n ? " " : "", fx_name((fx_kind_t)i));
    }
    printf("LAYER %u: program %u, octave %d, chicks %s\n", (unsigned)layer + 1,
           (unsigned)looper.program[layer], keymap.octave, chicks[0] ? chicks : "none");
}

/* The layers recorded with Pump: their CC11 ducks on every beat, at the loop's own time (MIDI_LINK_LEAD_US ahead). */
static void layers_pump(int64_t now)
{
    static int64_t sent_us;
    static int sent[LOOPER_LAYERS] = {-1, -1, -1, -1};
    if (now - sent_us < FX_PUMP_US) return;
    sent_us = now;
    int64_t at = now + MIDI_LINK_LEAD_US;
    for (size_t l = 0; l < LOOPER_LAYERS; l++) {
        if (!(looper.pump & (1u << l)) || l >= looper.n_layers) {
            sent[l] = -1;
            continue;
        }
        int level = looper.keys[l] * fx_pump_level(&fx, at) / 100;
        if (level == sent[l]) continue;
        sent[l] = level;
        uint8_t cc[3] = {(uint8_t)(0xb0 | (LOOP_CH + l)), 11, (uint8_t)level};
        send_at(cc, 3, NULL, &at);
        cc[0] = (uint8_t)(0xb0 | LOOP_ECHO_CH(l));
        send_at(cc, 3, NULL, &at);
    }
}

/* The chicks' effects: live, sent as it happens like the keys. */
static void fx_run(int64_t now)
{
    fx.keys = mixer.keys;
    fx_tick(&fx, now, send_fx, NULL);
    if (fx.restore_keys) { /* Pump went off: the Keys knob's level again */
        fx.restore_keys = false;
        mixer_send_fx(&mixer, MIXER_KEYS, send_midi, NULL);
    }
}

/* The knob: turning walks the screens (and the Layers screen's rows), its press on the
 * Layers screen mutes or brings back a layer. */
static void knob_event(knob_event_t knob)
{
    printf("KNOB  %s\n", knob == KNOB_CW ? "CW" : knob == KNOB_CCW ? "CCW" : "PRESS");
    last_knob = knob == KNOB_CW ? "right" : knob == KNOB_CCW ? "left" : "press";
    knob_at = esp_timer_get_time();
    int layers = (int)looper.n_layers; /* a layer being added can't be muted yet */
    if (knob == KNOB_PRESS) {
        /* The Layers screen: mute or bring back the row's layer (BLUE BIRD undoes since 2026-11-08). */
        if (screen_shown == UI_SCREEN_LAYERS) {
            int64_t at = esp_timer_get_time() + MIDI_LINK_LEAD_US;
            looper_mute(&looper, (size_t)layer_cursor, at, send_at, &at);
        }
    } else {
        ui_knob_turn(&screen_shown, &layer_cursor, knob == KNOB_CW ? 1 : -1, layers);
    }
}

/* The knob on the piano, and the tablet's. */
static void knob_events(void)
{
    knob_event_t knob;
    while (encoder_poll(&knob)) knob_event(knob);
    int step;
    while (midi_link_knob(&step)) knob_event(step > 0 ? KNOB_CW : step < 0 ? KNOB_CCW : KNOB_PRESS);
}

void app_main(void)
{
    mcp_init();
    ESP_ERROR_CHECK(encoder_init());
    pots_init();
    esp_err_t strip_err = strip_init();
    if (strip_err != ESP_OK) printf("LED strip: %s\n", esp_err_to_name(strip_err));
    esp_err_t dots_err = dots_init();
    if (dots_err != ESP_OK) printf("dot matrix: %s\n", esp_err_to_name(dots_err));
    if (USE_SCREEN) screen_init(); /* the state is kept without it, for ui_link.c */
    if (USE_WIFI) wifi_connect(WIFI_TIMEOUT_MS);
    midi_link_init("chicco-piano", USE_WIFI);
    ui_link_init();
    printf("\nesp32-piano key scanner: %u x %u, MIDI over %s\n", N_ROWS, N_COLS,
           USE_WIFI ? "WiFi and the USB cable" : "the USB cable (WiFi off)");
    /* The ROM's own rst: line is at 115200, unreadable at the console's 921600. */
    printf("reset reason: %d (1 power on, 3 software, 4 panic, 9 brownout: esp_reset_reason_t)\n",
           (int)esp_reset_reason());

    matrix_t matrix;
    matrix_init(&matrix);
    keymap_init(&keymap);
    fx_init(&fx);
    desk_init(&desk);
    decks_init(&decks);
    take_init(&take);
    fx_setup(send_midi, NULL);
    looper_init(&looper);
    beat_store_load(&rhythm);
    groove_init(&groove);
    grid_t now;
    grid_t prev;
    int64_t last_pass = esp_timer_get_time();
    int64_t next_pots = 0;
    int64_t next_ads = 0;
    int64_t next_leds = 0;
    while (true) {
        int64_t pass = esp_timer_get_time();
        if (pass - last_pass > SCAN_STALL_US) { /* the beat and keys waited this long */
            printf("SCAN  stalled %lld ms\n", (long long)(pass - last_pass) / 1000);
        }
        last_pass = pass;
        stats_begin(pass);
        scan(now);
        stats_lap(STATS_KEYS);
        desk_poll(pass);
        grids_update();
        if (matrix_feed(&matrix, now, prev)) {
            report(prev, matrix.stable);
            matrix_sync(&matrix, on_cell, NULL);
        }
        knob_events();
        stats_lap(STATS_EVENTS);
        int64_t t = esp_timer_get_time();
        /* The sequencers run MIDI_LINK_LEAD_US ahead; the PC plays each message at
         * its time. The beat sends at most one step a call, due at its next_us;
         * the loop gives each message's time in due_us; DEMO is stamped with the
         * tick's time (off by up to a scan). */
        int64_t ahead = t + MIDI_LINK_LEAD_US;
        decks_run(t, ahead);
        int64_t beat_due = rhythm.next_us;
        demo_tick(&demo, ahead, send_at, &ahead);
        fx_run(t);
        looper_tick(&looper, ahead, send_at, &looper.due_us);
        pass_mark(t, ahead);
        rhythm_tick(&rhythm, ahead, send_beat, &beat_due);
        clicks_run(ahead);
        stats_lap(STATS_SOUND);
        if (t >= next_pots) {
            next_pots = t + POT_PERIOD_US;
            pots_read(t);
        }
        stats_lap(STATS_SLIDERS);
        if (t >= next_ads) {
            next_ads = t + ADS_PERIOD_US;
            ads_read(t);
        }
        stats_lap(STATS_POTS);
        /* A layer just added keeps the filter and reverb it was played with. */
        static size_t frozen;
        if (looper.n_layers < frozen) frozen = looper.n_layers; /* undone or erased */
        looper.pump &= (uint8_t)((1u << looper.n_layers) - 1);
        for (; frozen < looper.n_layers; frozen++) {
            mixer.wide = fx.on[FX_WIDE];
            mixer_freeze_layer(&mixer, frozen, send_midi, NULL);
            looper.pluck[frozen] = mixer.layer_pluck[frozen];
            looper.keys[frozen] = mixer.layer_keys[frozen];
            if (fx.on[FX_PUMP])
                looper.pump |= (uint8_t)(1u << frozen); /* it keeps pumping (the user, 2026-12-17) */
            log_layer(frozen);
        }
        layers_pump(t);
        beat_tempo(t);
        metro_follow();
        beats_link(t);
        beats_save(t);
        dots_run(t);
        if (t >= next_leds) {
            next_leds = t + LEDS_PERIOD_US;
            leds_update(t);
        }
        stats_lap(STATS_REST);
        stats_update(&debug_stats, t);
        stats_begin(esp_timer_get_time()); /* the log lines above aren't a part */
        show(&matrix);
        stats_lap(STATS_SHOW);
        stats_scan(pass, esp_timer_get_time() - pass);
        vTaskDelay(pdMS_TO_TICKS(SCAN_PERIOD_MS));
    }
}
