#include "take.h"

#include <string.h>

#include "fx.h"
#include "keymap.h"

void take_init(take_t *t)
{
    memset(t, 0, sizeof(*t));
}

static bool get_bit(const uint8_t *bits, uint8_t n)
{
    return bits[n >> 3] & (1u << (n & 7));
}

static void set_bit(uint8_t *bits, uint8_t n, bool on)
{
    if (on) {
        bits[n >> 3] |= (uint8_t)(1u << (n & 7));
    } else {
        bits[n >> 3] &= (uint8_t)~(1u << (n & 7));
    }
}

static void out3(midi_send_fn out, void *ctx, uint8_t status, uint8_t n, uint8_t vel)
{
    uint8_t m[3] = {status, n, vel};
    out(m, 3, NULL, ctx);
}

void take_msg(take_t *t, const uint8_t *msg, size_t len, midi_send_fn out, void *ctx)
{
    static const uint8_t CH[2] = {KEY_CH, FX_ECHO_CH};
    if (len != 3) return;
    uint8_t kind = msg[0] & 0xf0;
    uint8_t ch = msg[0] & 0x0f;
    if (kind == 0xb0 && ch == KEY_CH && msg[1] == 64) { /* Hold: copied live to the echo channel too */
        t->pedal = msg[2] >= 64;
        if (t->pedal) return;
        for (int s = 0; s < 2; s++) {
            for (int n = 0; n < 128; n++) {
                if (!get_bit(t->hung[s], (uint8_t)n)) continue;
                set_bit(t->hung[s], (uint8_t)n, false);
                out3(out, ctx, 0x80 | CH[s], (uint8_t)n, 0);
            }
        }
        return;
    }
    if ((kind != 0x90 && kind != 0x80) || (ch != KEY_CH && ch != FX_ECHO_CH)) return;
    int s = ch == FX_ECHO_CH;
    uint8_t n = msg[1] & 0x7f;
    uint8_t *count = &t->on[s][n];
    if (kind == 0x90 && msg[2]) {
        if (*count || get_bit(t->hung[s], n)) out3(out, ctx, 0x80 | ch, n, 0); /* retriggered */
        set_bit(t->hung[s], n, false);
        if (*count < 255) (*count)++;
        out3(out, ctx, 0x90 | ch, n, msg[2]);
        return;
    }
    if (!*count) return;
    (*count)--;
    if (*count) return; /* another source still holds it */
    if (t->pedal) {
        set_bit(t->hung[s], n, true);
    } else {
        out3(out, ctx, 0x80 | ch, n, 0);
    }
}
