#include "slider.h"

/* A log-taper track as two straight halves: the reading -> the lever's place. */
static int straight(int raw, int mid)
{
    if (raw <= mid) return raw * 2048 / mid;
    return 2048 + (raw - mid) * 2047 / (SLIDER_RAW - mid);
}

bool slider_feed(slider_t *s, int raw, int mid)
{
    int32_t x = raw * 16;
    bool fresh = !s->primed;
    s->primed = true;
    s->filt = fresh ? x : s->filt + (x - s->filt) / SLIDER_SMOOTH;
    int at = straight((s->filt + 8) / 16, mid);
    int moved = at - s->at;
    bool end = at == 0 || at == SLIDER_RAW;
    if (!fresh && moved < SLIDER_STEP && moved > -SLIDER_STEP && !(end && moved)) return false;
    s->at = at;
    return true;
}
