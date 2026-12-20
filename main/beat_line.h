#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "rhythm.h"

/* A beat as one line of text, between the toy and the PC's list of beats (tools/beats.py, docs/beats.html):
 *
 *   <sum> <style> <bpm> <steps> <from> <hits><loud> <name>
 *
 * sum: 2 hex digits, the 8-bit sum of every character after "<sum> " (the cable can garble, and a beat is
 * kept in flash). style and from: 0-7, the style buttons' order; style 8 the draft. hits and loud: 8 hex digits a drum. The
 * name can have spaces or be empty. "<sum> <style> -" is the toy's own beat again. Pure, host-tested. */
#define BEAT_LINE_MAX 192

/* Writes style's beat (NULL: "-") into out. */
void beat_line_write(char out[BEAT_LINE_MAX], size_t style, const rhythm_beat_t *beat);

typedef enum {
    BEAT_LINE_BAD, /* garbled, or not a beat the toy can play */
    BEAT_LINE_BEAT,
    BEAT_LINE_ORIGINAL, /* "-" */
} beat_line_t;

beat_line_t beat_line_read(const char *line, size_t *style, rhythm_beat_t *beat);
