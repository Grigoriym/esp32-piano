#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* MIDI over UDP to the PC bridge (tools/piano_bridge.c), protocol:
 *   PC -> toy, port MIDI_LINK_PORT: "HELLO", once a second. The toy sends
 *     to the address and port the last HELLO came from.
 *   toy -> PC: 2-byte sequence number, 4-byte send time (the toy's clock, us,
 *     wraps), 2-byte delay (100 us units: play this long after the send time;
 *     0 = at once), all big endian, + one MIDI message. Sent twice; the PC
 *     drops the copy. Covers a lost packet, which as a lost note off would
 *     leave a note hanging.
 *   The PC maps the toy's clock to its own from the fastest recent packets and
 *   holds a delayed message until its time: WiFi jitter (15-25 ms seen,
 *   2026-11-03) then doesn't reach the beat, which is sent MIDI_LINK_LEAD_US
 *   early.
 * The toy is found as <hostname>.local (mDNS).
 *
 * The same packets also go over the USB cable (the console UART, 921600 baud)
 * while the bridge says "HELLO\n" there once a second: framed as 0xF5, length,
 * packet, 8-bit sum of the packet, between the log lines. Once, not twice. Both
 * ways carry the same sequence number, so the bridge plays the first to arrive. */
#define MIDI_LINK_PORT 21928
#define MIDI_LINK_LEAD_US \
    150000 /* how early sequenced MIDI (beat, DEMO, loop) is sent; 60 ms let ~1% arrive late */

/* Starts the cable link; with wifi, also mDNS and the UDP HELLO listener (call after WiFi is up or retrying). */
void midi_link_init(const char *hostname, bool wifi);

/* True while a HELLO came in the last 3 s, over WiFi or the cable. */
bool midi_link_connected(void);

/* Send one MIDI message (status byte + data bytes) to sound at once; dropped
 * when not connected. */
void midi_link_send(const uint8_t *msg, size_t len);

/* The same, to sound at at_us (esp_timer time); a time already past: at once. */
void midi_link_send_at(const uint8_t *msg, size_t len, int64_t at_us);

/* The next message from the DJ desk (main/desk.h), which the bridge passes down the cable as
 * "DESK ss dd dd" lines; false when none is waiting. */
bool midi_link_desk(uint8_t msg[3]);

/* The next line from the PC's list of beats (tools/beats.py, through the bridge): "BEAT ?", "BEAT <beat_line.h>"
 * or "KEPT <name>"; false when none is waiting. */
#define MIDI_LINK_LINE 200
bool midi_link_beat(char line[MIDI_LINK_LINE]);

/* The screen's picture for the tablet (ui_link.c), one ui_wire.h packet a call, on the cable only: framed as
 * 0xF6 (not 0xF5: never taken for MIDI), length, packet, 8-bit sum. midi_link_cable: the bridge says HELLO there;
 * midi_link_idle: nothing is waiting to go out, so a note sent next is held up by this one packet only. */
bool midi_link_cable(void);
bool midi_link_idle(void);
void midi_link_screen(const uint8_t *pkt, size_t len);

/* The next turn of the screen's knob from the tablet ("KNOB +1", "KNOB -1", "KNOB press" down the cable): 1, -1,
 * 0 for a press; false when none is waiting. */
bool midi_link_knob(int *step);

/* The Spectrum screen's bars (tools/scope.py on the PC, "SCOPE" lines down the cable): the latest
 * MIDI_LINK_SCOPE_N band levels, 0..63, bass first, into out. Returns how many have come so far. */
#define MIDI_LINK_SCOPE_N 32
uint32_t midi_link_scope(uint8_t out[MIDI_LINK_SCOPE_N]);
