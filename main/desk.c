#include "desk.h"

void desk_init(desk_t *d)
{
    *d = (desk_t){0};
}

static desk_action_t act(desk_kind_t kind)
{
    return (desk_action_t){.kind = kind, .layer = -1};
}

static desk_action_t note(uint8_t n)
{
    if (n >= 1 && n <= DESK_LAYERS) return (desk_action_t){.kind = DESK_MUTE, .layer = n - 1};
    switch (n) {
        case 0x15: return act(DESK_BEAT);
        case 0x16: return act(DESK_METRO);
        case 0x11: return (desk_action_t){.kind = DESK_LOAD, .layer = -1, .deck = 0};
        case 0x25: return (desk_action_t){.kind = DESK_LOAD, .layer = -1, .deck = 1};
        case 0x0f: return (desk_action_t){.kind = DESK_PLAY, .layer = -1, .deck = 0};
        case 0x23: return (desk_action_t){.kind = DESK_PLAY, .layer = -1, .deck = 1};
        case 0x0e:
        case 0x22: return act(DESK_REPLAY);
        case 0x12:
        case 0x26: return act(DESK_UNDO);
        default: return act(DESK_NONE);
    }
}

desk_action_t desk_event(desk_t *d, const uint8_t msg[3], int64_t now_us)
{
    uint8_t kind = msg[0] & 0xf0;
    uint8_t n = msg[1];
    uint8_t v = msg[2] & 0x7f;
    if (kind == 0x90) return v ? note(n) : act(DESK_NONE); /* a press; its release does nothing */
    if (kind != 0xb0) return act(DESK_NONE);
    if (n == 0x30 || n == 0x31) {
        int step = v == 1 ? DESK_BEND_STEP : v == 0x7f ? -DESK_BEND_STEP : 0;
        if (!step) return act(DESK_NONE);
        d->bend += step;
        if (d->bend > 8191) d->bend = 8191;
        if (d->bend < -8192) d->bend = -8192;
        d->bend_us = now_us;
        return act(DESK_BEND);
    }
    return act(DESK_NONE);
}

bool desk_bend_release(desk_t *d, int64_t now_us)
{
    if (!d->bend || now_us - d->bend_us < DESK_BEND_IDLE_US) return false;
    d->bend = 0;
    return true;
}
