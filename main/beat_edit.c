#include "beat_edit.h"

#include <string.h>

int beat_edit_bar(const beat_edit_t *e, const rhythm_t *r, size_t style)
{
    return rhythm_now(r, style).steps > BEAT_EDIT_STEPS ? e->bar : 0;
}

static void remember(beat_edit_t *e, const rhythm_t *r, size_t style)
{
    rhythm_beat(r, style, &e->before);
    e->undo_own = rhythm_is_own(r, style);
    e->undo_style = style;
    e->can_undo = true;
}

static beat_edit_result_t undo(beat_edit_t *e, rhythm_t *r, size_t style)
{
    if (!e->can_undo || e->undo_style != style) return BEAT_EDIT_NONE;
    rhythm_beat_t back = e->before;
    bool own = e->undo_own;
    remember(e, r, style); /* pressed again: forward */
    rhythm_set_own(r, style, own ? &back : NULL);
    return BEAT_EDIT_CHANGED;
}

/* The draft starts from the style button's beat. */
static beat_edit_result_t copy_button(beat_edit_t *e, rhythm_t *r)
{
    rhythm_beat_t b;
    rhythm_beat(r, e->button, &b);
    b.name[0] = 0; /* it won't stay that beat */
    remember(e, r, RHYTHM_DRAFT);
    rhythm_set_own(r, RHYTHM_DRAFT, &b);
    return BEAT_EDIT_CHANGED;
}

beat_edit_result_t beat_edit_key(beat_edit_t *e, rhythm_t *r, size_t style, size_t key)
{
    if (style >= RHYTHM_BEATS) return BEAT_EDIT_NONE;
    if (key < BEAT_EDIT_STEPS) {
        uint32_t bit = 1ul << (key + (size_t)beat_edit_bar(e, r, style) * BEAT_EDIT_STEPS);
        rhythm_beat_t b;
        remember(e, r, style);
        rhythm_beat(r, style, &b);
        b.hits[e->drum] ^= bit;
        if (b.hits[e->drum] & bit) {
            b.loud[e->drum] |= bit;
        } else {
            b.loud[e->drum] &= ~bit;
        }
        rhythm_set_own(r, style, &b);
        return BEAT_EDIT_CHANGED;
    }
    _Static_assert(BEAT_EDIT_KEY_DRUM + RHYTHM_DRUMS < BEAT_EDIT_KEY_BAR, "a key per drum and the gap");
    if (key < BEAT_EDIT_KEY_DRUM + RHYTHM_DRUMS) {
        e->drum = (int)(key - BEAT_EDIT_KEY_DRUM);
        return BEAT_EDIT_PICKED;
    }
    switch (key) {
        case BEAT_EDIT_KEY_BAR:
            if (rhythm_now(r, style).steps <= BEAT_EDIT_STEPS) return BEAT_EDIT_NONE;
            e->bar = !e->bar;
            return BEAT_EDIT_BAR;
        case BEAT_EDIT_KEY_KEEP: return BEAT_EDIT_KEEP;
        case BEAT_EDIT_KEY_UNDO: return undo(e, r, style);
        case BEAT_EDIT_KEY_ORIGINAL:
            if (style == RHYTHM_DRAFT) return copy_button(e, r);
            if (!rhythm_is_own(r, style)) return BEAT_EDIT_NONE;
            remember(e, r, style);
            rhythm_set_own(r, style, NULL);
            return BEAT_EDIT_CHANGED;
        case BEAT_EDIT_KEY_EMPTY: {
            rhythm_beat_t none; /* its tempo and length stay */
            remember(e, r, style);
            rhythm_beat(r, style, &none);
            memset(none.hits, 0, sizeof(none.hits));
            memset(none.loud, 0, sizeof(none.loud));
            rhythm_set_own(r, style, &none);
            return BEAT_EDIT_CHANGED;
        }
        default: return BEAT_EDIT_NONE;
    }
}

void beat_edit_put(beat_edit_t *e, rhythm_t *r, size_t style, const rhythm_beat_t *beat)
{
    if (style >= RHYTHM_BEATS) return;
    remember(e, r, style);
    rhythm_set_own(r, style, beat);
}

bool beat_edit_tempo(beat_edit_t *e, rhythm_t *r, size_t style, int bpm, bool again)
{
    if (style >= RHYTHM_BEATS) return false;
    if (bpm < RHYTHM_BPM_MIN) bpm = RHYTHM_BPM_MIN;
    if (bpm > RHYTHM_BPM_MAX) bpm = RHYTHM_BPM_MAX;
    rhythm_beat_t b;
    rhythm_beat(r, style, &b);
    if (b.bpm == bpm) return false;
    if (!again || !e->can_undo || e->undo_style != style) remember(e, r, style);
    b.bpm = (uint8_t)bpm;
    rhythm_set_own(r, style, &b);
    return true;
}
