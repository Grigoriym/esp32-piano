/* Every ESP32 pin the firmware uses, one set per board; docs/wiring.html draws the same (a tab per board).
 * The board is the build's target: idf.py set-target esp32 | esp32s3. */
#pragma once

#include "sdkconfig.h"

#if CONFIG_IDF_TARGET_ESP32S3

/* ESP32-S3 DevKitC-1 (44 pins). 12/13 are shorted on one of the boards owned. */
#define PIN_I2C_SDA   10
#define PIN_I2C_SCL   11
#define PIN_TFT_SCLK  4
#define PIN_TFT_MOSI  5
#define PIN_TFT_CS    6
#define PIN_TFT_DC    7
#define PIN_TFT_RST   15
#define PIN_KNOB_CLK  16
#define PIN_KNOB_DT   17
#define PIN_KNOB_SW   18
#define PIN_DOTS_DIN  42
#define PIN_DOTS_CLK  41
#define PIN_DOTS_CS   40
#define PIN_STRIP     38
#define PIN_SWITCH    14
#define PIN_BOARD_LED 48            /* the board's own big RGB LED, a WS2812 */
#define ADC_CH_PHASER ADC_CHANNEL_0 /* GPIO1 */
#define ADC_CH_DRIVE  ADC_CHANNEL_1 /* GPIO2 */
#define ADC_CH_VOLUME ADC_CHANNEL_7 /* GPIO8 */
#define ADC_CH_TONE   ADC_CHANNEL_8 /* GPIO9 */

#elif CONFIG_IDF_TARGET_ESP32

/* The plain ESP32 DevKit (30 pins): the pins the toy had on it until 2026-11-21, plus the sliders and the
 * switch. Free: D2 and D12 (boot pins, leave them), VP, VN (inputs only). */
#define PIN_I2C_SDA   21
#define PIN_I2C_SCL   22
#define PIN_TFT_SCLK  14
#define PIN_TFT_MOSI  13
#define PIN_TFT_CS    15
#define PIN_TFT_DC    4
#define PIN_TFT_RST   5
#define PIN_KNOB_CLK  18
#define PIN_KNOB_DT   19
#define PIN_KNOB_SW   23
#define PIN_DOTS_DIN  25
#define PIN_DOTS_CLK  26
#define PIN_DOTS_CS   27
#define PIN_STRIP     17            /* printed TX2 */
#define PIN_SWITCH    16            /* printed RX2 */
#define ADC_CH_PHASER ADC_CHANNEL_5 /* D33 */
#define ADC_CH_DRIVE  ADC_CHANNEL_4 /* D32 */
#define ADC_CH_VOLUME ADC_CHANNEL_6 /* D34 */
#define ADC_CH_TONE   ADC_CHANNEL_7 /* D35 */

#else
#error "no pins for this chip: add them here"
#endif
