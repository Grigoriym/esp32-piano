/*
 * PC side of the toy's MIDI over WiFi (protocol: main/midi_link.h).
 * Creates the ALSA sequencer port "Chicco Piano" (it stays while this runs,
 * whether the toy is on or not), says HELLO to the toy once a second and
 * passes what comes back to the port, dropping the duplicate copies. A message
 * with a delay waits until its time on the toy's clock, mapped to ours from
 * the fastest packets of the last few seconds (the slowest WiFi trip then only
 * eats into the toy's lead instead of shifting the beat).
 *
 * HELLO is held back until something (FluidSynth) is connected to the port: the toy
 * sends its settings (reverb, filter, bend range, sounds) the moment it hears HELLO,
 * and before the route exists they were lost (2026-11-08: the live keys played with
 * the preset's reverb, the loop layers with the pot's +100%). The toy counts a link as
 * new (and resends) only after 3 s without HELLO, so a bridge also stays quiet for its
 * first HELLO_QUIET_S: a quick service restart would otherwise look like the same link.
 *
 * The same packets come over the USB cable too (main/midi_link.h): the serial
 * port is opened when given, HELLO goes there as well, and whichever copy of a
 * message comes first plays. The toy's log lines on the cable go to
 * build-host/toy-serial.log. The port is held exclusively: stop this to flash.
 *
 * The Hercules DJ Control MP3 e2 (2026-12-17): not a MIDI device on Linux, it sends 3-byte MIDI
 * messages on its bulk endpoint 0x82 (Mixxx's mapping). A thread reads it with libusb and each
 * message goes down the cable as a line "DESK ss dd dd" (hex); the toy acts on it (main/desk.c).
 *
 * Its two decks (2026-12-22, main/deck.h): the songs play from here (tools/deck_player.c) into the ALSA
 * ports 1 and 2, on the toy's clock, as the toy's "DECK ..." log lines say. The desk's faders, EQ knobs
 * and crossfader go to those ports too (channel 16), not to the toy.
 *
 * The Scope screen's wave (tools/scope.py, 2026-12-17) comes as "SCOPE ..." datagrams on
 * 127.0.0.1:SCOPE_PORT and goes down the cable as a line too; so do the list of beats' lines
 * ("BEAT ...", "KEPT ...", tools/beats.py, 2026-12-20).
 *
 * What the toy's screen shows comes up the cable as frames of its own (0xF6, main/ui_wire.h) and goes on, a
 * packet each, as UDP to 127.0.0.1:UI_WIRE_PORT for the tablet; nobody listening is fine. The Spectrum's packet is
 * made here from scope.py's line, while the toy's come. Its knob ("KNOB +1")
 * comes on SCOPE_PORT like the other lines.
 *
 * Build: gcc -O2 -Wall -o build-host/piano_bridge tools/piano_bridge.c tools/deck_player.c main/deck.c main/ui_wire.c -lasound -lpthread -lusb-1.0
 * Usage: piano_bridge [host [serial port]]   (default chicco-piano.local, no cable)
 */
#define _GNU_SOURCE /* ppoll */
#include <alsa/asoundlib.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <poll.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#include "../main/ui_wire.h"
#include "deck_player.h"
#include <libusb-1.0/libusb.h>

#define PORT           21928
#define BEHIND         2000 /* a sequence number further back than this: the toy restarted */
#define SERIAL_LOG     "build-host/toy-serial.log"
#define SERIAL_LOG_MAX (20 * 1024 * 1024)
#define HEADER         8       /* sequence, send time, delay */
#define PENDING        512     /* delayed messages waiting */
#define SAMPLES        128     /* clock samples kept */
#define WINDOW_US      5000000 /* clock offset: the fastest packet of the last 5 s (clocks drift) */
/* The toy's clock this far behind the newest send time: it restarted (its clock starts again at 0).
 * Not a late packet's offset: 2026-11-09 a WiFi queue ~1 s behind (an effect pot's NRPN flood) was
 * read as a restart 806 times in 13 s, each one dropping the clock sync, and the song froze. */
#define RESET_US    10000000
#define SLOW_KEY_US 30000 /* a live key this much slower than the fastest packets is logged */
#define LATE_KEPT   16    /* late messages whose other copy is watched for */
#define STALL_US    20000 /* the bridge's own loop held up this long is logged */

static double now_s(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

static int64_t now_us(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
}

/* The toy's clock in ours: offset = min(arrival - send time) over the window. */
static struct {
    int64_t at[SAMPLES], d[SAMPLES];
    int n, next;
    uint32_t last_raw;
    int64_t last_sent; /* the toy's send time, unwrapped */
    int64_t sent;      /* the newest packet's own */
    int64_t offset;    /* the last one known: a quiet toy leaves the window empty, the decks play on */
    bool restarted;    /* since the decks last looked */
} clk;

static int64_t clock_offset(int64_t now)
{
    int64_t best = INT64_MAX;
    for (int i = 0; i < clk.n; i++) {
        if (now - clk.at[i] <= WINDOW_US && clk.d[i] < best) best = clk.d[i];
    }
    return best;
}

/* A packet sent at raw (toy us) arrived now: returns its send time in our clock. Every copy is a
 * sample; an older one (a late copy, the other path ahead of it) doesn't move the reference. */
static int64_t clock_map(uint32_t raw, int64_t now)
{
    int32_t step = (int32_t)(raw - clk.last_raw);
    if (clk.n && step < -RESET_US) {
        printf("toy clock went back %d s: restarted\n", -step / 1000000);
        clk.n = 0;
        clk.restarted = true;
    }
    int64_t sent = clk.n ? clk.last_sent + step : raw;
    if (!clk.n || step >= 0) {
        clk.last_raw = raw;
        clk.last_sent = sent;
    }
    clk.at[clk.next] = now;
    clk.d[clk.next] = now - sent;
    clk.next = (clk.next + 1) % SAMPLES;
    clk.n = clk.n < SAMPLES ? clk.n + 1 : SAMPLES;
    clk.sent = sent;
    clk.offset = clock_offset(now);
    return sent + clk.offset;
}

/* Now, on the toy's clock. */
static int64_t toy_now(void)
{
    int64_t now = now_us();
    int64_t offset = clock_offset(now);
    if (offset != INT64_MAX) clk.offset = offset;
    return now - clk.offset;
}

typedef struct {
    int64_t at;
    uint32_t order; /* same time: first come first */
    uint8_t msg[3];
    int len;
} pending_t;

static pending_t pending[PENDING];
static int n_pending;
static uint32_t order;

static void play(snd_seq_t *seq, int port, snd_midi_event_t *parser, const uint8_t *msg, int len)
{
    snd_seq_event_t ev;
    snd_midi_event_reset_encode(parser);
    snd_seq_ev_clear(&ev);
    if (snd_midi_event_encode(parser, msg, len, &ev) > 0 && ev.type != SND_SEQ_EVENT_NONE) {
        snd_seq_ev_set_source(&ev, port);
        snd_seq_ev_set_subs(&ev);
        snd_seq_ev_set_direct(&ev);
        snd_seq_event_output_direct(seq, &ev);
    }
}

typedef struct {
    snd_seq_t *seq;
    snd_midi_event_t *parser;
    int port[DECKS];
} decks_out_t;

static void deck_out(void *ctx, int deck, const uint8_t *msg, int len)
{
    decks_out_t *o = ctx;
    play(o->seq, o->port[deck], o->parser, msg, len);
}

/* The desk's faders, knobs and crossfader (Mixxx's numbers) to the decks' strips on the synth; false: another
 * control, the toy's. */
static bool desk_mix(decks_out_t *o, const uint8_t *m)
{
    static const uint8_t STRIP[] = {DECK_CC_VOLUME, DECK_CC_HIGH, DECK_CC_MID,
                                    DECK_CC_LOW}; /* 0x34.. and 0x39.. */
    if (m[0] != 0xb0 || m[1] < 0x34 || m[1] > 0x3c) return false;
    uint8_t out[3] = {0xb0 | DECK_CTL_CH, DECK_CC_XFADE, m[2] & 0x7f};
    if (m[1] == 0x38) {
        for (int d = 0; d < DECKS; d++) deck_out(o, d, out, 3);
        return true;
    }
    int d = m[1] > 0x38;
    out[1] = STRIP[m[1] - (d ? 0x39 : 0x34)];
    deck_out(o, d, out, 3);
    return true;
}

/* A log line of the toy's that is an order for the decks. */
static void deck_line(const char *line)
{
    deck_line_t d;
    if (strncmp(line, "DECK  ", 6) != 0) return;
    if (!deck_line_read(line, &d)) {
        printf("deck: a garbled order: %s\n", line);
        return;
    }
    deck_player_order(&d, clk.last_sent + (int32_t)(d.at_us - clk.last_raw));
}

/* Plays every waiting message that is due, oldest first. */
static void play_due(snd_seq_t *seq, int port, snd_midi_event_t *parser)
{
    int64_t now = now_us();
    while (true) {
        int first = -1;
        for (int i = 0; i < n_pending; i++) {
            if (pending[i].at > now) continue;
            if (first < 0 || pending[i].at < pending[first].at
                || (pending[i].at == pending[first].at && pending[i].order < pending[first].order)) {
                first = i;
            }
        }
        if (first < 0) return;
        play(seq, port, parser, pending[first].msg, pending[first].len);
        pending[first] = pending[--n_pending];
    }
}

/* The toy's address, looked up in a thread of its own: when the mDNS cache entry
 * runs out (~every 2 min) a lookup waits ~250-290 ms on the network, and in the
 * main loop that held up everything, cable included (measured 2026-11-04). */
static pthread_mutex_t found_lock = PTHREAD_MUTEX_INITIALIZER;
static struct sockaddr_in found_addr;
static bool found_any;

static bool resolve(const char *host, struct sockaddr_in *out);

static void *resolve_thread(void *arg)
{
    const char *host = arg;
    while (true) {
        struct sockaddr_in a;
        if (resolve(host, &a)) { /* each time: the toy's IP may change */
            pthread_mutex_lock(&found_lock);
            found_addr = a;
            found_any = true;
            pthread_mutex_unlock(&found_lock);
        }
        sleep(1);
    }
    return NULL;
}

static bool resolve(const char *host, struct sockaddr_in *out)
{
    struct addrinfo hints = {.ai_family = AF_INET, .ai_socktype = SOCK_DGRAM};
    struct addrinfo *res;
    if (getaddrinfo(host, NULL, &hints, &res) != 0) {
        return false;
    }
    *out = *(struct sockaddr_in *)res->ai_addr;
    out->sin_port = htons(PORT);
    freeaddrinfo(res);
    return true;
}

/* Sequence numbers seen: a copy (the second WiFi copy, or the WiFi one after
 * the cable's) is dropped, however late it comes. */
static uint8_t seen[65536 / 8];
static uint16_t highest;
static bool any_seen;

static bool seen_bit(uint16_t s)
{
    return seen[s / 8] & (1u << (s % 8));
}

static void mark(uint16_t s, bool on)
{
    if (on) {
        seen[s / 8] |= (uint8_t)(1u << (s % 8));
    } else {
        seen[s / 8] &= (uint8_t)~(1u << (s % 8));
    }
}

static bool is_copy(uint16_t s)
{
    int diff = (int16_t)(s - highest);
    if (!any_seen || diff < -BEHIND) { /* first, or the toy restarted */
        memset(seen, 0, sizeof(seen));
        any_seen = true;
        highest = s;
        mark(s, true);
        return false;
    }
    if (diff > 0) {
        for (uint16_t i = highest + 1; i != (uint16_t)(s + 1); i++) mark(i, false);
        highest = s;
        mark(s, true);
        return false;
    }
    bool copy = seen_bit(s);
    mark(s, true);
    return copy;
}

/* The cable, raw at 921600. Opening raises DTR and RTS together, which doesn't
 * reset the board; dropping RTS before DTR keeps EN up (dropping DTR first
 * would reset it, as pyserial does). */
static int serial_open(const char *path)
{
    int fd = open(path, O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd < 0) return -1;
    int bits = TIOCM_RTS;
    ioctl(fd, TIOCMBIC, &bits);
    bits = TIOCM_DTR;
    ioctl(fd, TIOCMBIC, &bits);
    if (ioctl(fd, TIOCEXCL) != 0) { /* esptool then says the port is busy */
        close(fd);
        return -1;
    }
    struct termios tio;
    tcgetattr(fd, &tio);
    cfmakeraw(&tio);
    tio.c_cflag &= ~(HUPCL | CRTSCTS);
    tio.c_cflag |= CLOCAL | CREAD;
    cfsetispeed(&tio, B921600);
    cfsetospeed(&tio, B921600);
    tcsetattr(fd, TCSANOW, &tio);
    return fd;
}

/* A packet of the toy's screen to whoever draws it (the tablet's sender). */
static void screen_out(const uint8_t *pkt, int len)
{
    static int out = -1;
    if (out < 0) out = socket(AF_INET, SOCK_DGRAM | SOCK_NONBLOCK, 0);
    struct sockaddr_in to = {
        .sin_family = AF_INET, .sin_port = htons(UI_WIRE_PORT), .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
    sendto(out, pkt, (size_t)len, 0, (struct sockaddr *)&to, sizeof(to));
}

/* The Spectrum for the tablet, straight from scope.py: its values needn't go down the cable and back. A picture
 * goes when it differs, else once a second; live false: none came for a second. Only while the toy's own
 * packets come, so silence still means the toy is gone. */
static struct {
    uint8_t levels[UI_SCOPE_N];
    uint32_t frame;
    double came, sent, toy; /* now_s() of scope.py's last line, our last packet, the toy's last one */
} spectrum = {.came = -10, .sent = -10, .toy = -10};

static void spectrum_out(double t)
{
    if (t - spectrum.toy > 2.0) return;
    uint8_t pkt[UI_WIRE_MAX];
    size_t n = ui_wire_scope(pkt, spectrum.levels, spectrum.frame, t - spectrum.came < 1.0);
    screen_out(pkt, (int)n);
    spectrum.sent = t;
}

/* "SCOPE " + a char a band ('0' + 0..63); other lines aren't for the tablet. */
static void spectrum_line(const char *line, ssize_t n, double t)
{
    if (n != 6 + UI_SCOPE_N || memcmp(line, "SCOPE ", 6) != 0) return;
    uint8_t levels[UI_SCOPE_N];
    for (int i = 0; i < UI_SCOPE_N; i++) {
        int v = line[6 + i] - '0';
        if (v < 0 || v > 63) return;
        levels[i] = (uint8_t)v;
    }
    bool same = t - spectrum.came < 1.0 && memcmp(levels, spectrum.levels, sizeof(levels)) == 0;
    spectrum.came = t;
    if (same) return; /* the once-a-second one is enough */
    memcpy(spectrum.levels, levels, sizeof(levels));
    spectrum.frame++;
    spectrum_out(t);
}

/* Splits the cable's bytes into frames (0xF5 MIDI or 0xF6 screen, length, packet, sum) and log text. */
typedef struct {
    uint8_t buf[UI_WIRE_MAX + 1]; /* packet + sum */
    int n, want;                  /* want 0: in text */
    bool screen;                  /* this frame is the screen's, not MIDI */
    char line[256];
    int line_n;
    bool heard; /* a whole frame or a readable line came since the cable was opened */
    FILE *log;
} serial_parser_t;

static bool readable(const char *s, int n)
{
    if (n < 5) return false;
    for (int i = 0; i < n; i++) {
        if (s[i] < 0x20 || s[i] > 0x7e) return false;
    }
    return true;
}

/* Feeds one byte; returns the packet length when a MIDI frame completed (in p->buf). The screen's go out here. */
static int serial_feed(serial_parser_t *p, uint8_t c)
{
    if (p->want == 0) {
        if (c == 0xf5 || c == 0xf6) {
            p->screen = c == 0xf6;
            p->want = -1; /* length next */
            return 0;
        }
        if (c == '\n' || p->line_n == (int)sizeof(p->line) - 1) {
            p->line[p->line_n] = 0;
            if (readable(p->line, p->line_n)) p->heard = true;
            deck_line(p->line);
            if (p->log) {
                fprintf(p->log, "%.*s\n", p->line_n, p->line);
                fflush(p->log);
                if (ftell(p->log)
                    > SERIAL_LOG_MAX) { /* from the start, for tools/beats.py too, which follows it */
                    rewind(p->log);
                    if (ftruncate(fileno(p->log), 0) != 0) printf("log: not emptied\n");
                }
            }
            p->line_n = 0;
        } else if (c != '\r') {
            p->line[p->line_n++] = (char)c;
        }
        return 0;
    }
    if (p->want == -1) {
        if (p->screen ? c < 2 || c > UI_WIRE_MAX
                      : c < HEADER + 1 || c > HEADER + 3) { /* not a frame: back to text */
            p->want = 0;
            return 0;
        }
        p->want = c + 1; /* packet + sum */
        p->n = 0;
        return 0;
    }
    p->buf[p->n++] = c;
    if (p->n < p->want) return 0;
    int len = p->want - 1;
    p->want = 0;
    uint8_t sum = 0;
    for (int i = 0; i < len; i++) sum += p->buf[i];
    if (sum != p->buf[len]) return 0;
    p->heard = true;
    if (p->screen) {
        screen_out(p->buf, len);
        spectrum.toy = now_s();
        return 0;
    }
    return len;
}

typedef struct {
    uint16_t seq;
    int64_t at; /* 0: free */
} late_t;
static late_t late_seq[LATE_KEPT];
static int late_next;

#define CABLE_DEAF_S  3.0 /* no sense from the toy this long after a HELLO: open the cable again */
#define HELLO_QUIET_S 3.5 /* the toy's HELLO timeout (main/midi_link.c) + a margin */

/* FluidSynth reads from the port: the route to the synth exists. By name: the live
 * page's aseqdump (tools/live_server.py) reads from it too. */
static bool synth_listening(snd_seq_t *seq, int port)
{
    snd_seq_query_subscribe_t *q;
    snd_seq_query_subscribe_alloca(&q);
    snd_seq_addr_t self = {.client = (unsigned char)snd_seq_client_id(seq), .port = (unsigned char)port};
    snd_seq_query_subscribe_set_root(q, &self);
    snd_seq_query_subscribe_set_type(q, SND_SEQ_QUERY_SUBS_READ);
    snd_seq_query_subscribe_set_index(q, 0);
    snd_seq_client_info_t *info;
    snd_seq_client_info_alloca(&info);
    while (snd_seq_query_port_subscribers(seq, q) >= 0) {
        const snd_seq_addr_t *a = snd_seq_query_subscribe_get_addr(q);
        if (snd_seq_get_any_client_info(seq, a->client, info) >= 0
            && strncmp(snd_seq_client_info_get_name(info), "FLUID", 5) == 0)
            return true;
        snd_seq_query_subscribe_set_index(q, snd_seq_query_subscribe_get_index(q) + 1);
    }
    return false;
}

#define SCOPE_PORT 21930 /* tools/scope.py */
#define DESK_VID   0x06f8
#define DESK_PID   0xb105
#define DESK_EP    0x82
static int desk_pipe[2]; /* the desk thread -> the main loop, which owns the cable */

/* The interface that has the endpoint, or -1. */
static int desk_interface(libusb_device *dev)
{
    struct libusb_config_descriptor *cfg;
    if (libusb_get_active_config_descriptor(dev, &cfg) != 0) return -1;
    int found = -1;
    for (int i = 0; i < cfg->bNumInterfaces && found < 0; i++) {
        const struct libusb_interface_descriptor *alt = &cfg->interface[i].altsetting[0];
        for (int e = 0; e < alt->bNumEndpoints; e++) {
            if (alt->endpoint[e].bEndpointAddress == DESK_EP) found = alt->bInterfaceNumber;
        }
    }
    libusb_free_config_descriptor(cfg);
    return found;
}

/* Reads the desk while it's plugged in, tries again every 2 s when it isn't. */
static void *desk_thread(void *arg)
{
    (void)arg;
    libusb_context *ctx;
    if (libusb_init(&ctx) != 0) {
        printf("desk: no libusb\n");
        return NULL;
    }
    bool said_missing = false;
    while (true) {
        libusb_device_handle *h = libusb_open_device_with_vid_pid(ctx, DESK_VID, DESK_PID);
        int itf = h ? desk_interface(libusb_get_device(h)) : -1;
        if (h && itf >= 0) {
            libusb_set_auto_detach_kernel_driver(h, 1);
            if (libusb_claim_interface(h, itf) != 0) itf = -1;
        }
        if (!h || itf < 0) {
            if (h) libusb_close(h);
            if (!said_missing) printf("desk: not found (Hercules %04x:%04x)\n", DESK_VID, DESK_PID);
            said_missing = true;
            sleep(2);
            continue;
        }
        printf("desk: Hercules DJ Control MP3 e2 open\n");
        said_missing = false;
        while (true) {
            uint8_t buf[64];
            int got = 0;
            int r = libusb_bulk_transfer(h, DESK_EP, buf, sizeof(buf), &got, 1000);
            if (r == LIBUSB_ERROR_TIMEOUT) continue;
            if (r != 0) break;
            for (int i = 0; i + 2 < got; i += 3) {
                if (write(desk_pipe[1], buf + i, 3) != 3) break;
            }
        }
        printf("desk: gone\n");
        libusb_release_interface(h, itf);
        libusb_close(h);
        sleep(1); /* unplugged, it still opens for a moment: hundreds of tries a second */
    }
    return NULL;
}

int main(int argc, char **argv)
{
    const char *host = argc > 1 ? argv[1] : "chicco-piano.local";
    const char *serial_path = argc > 2 ? argv[2] : NULL;
    int ser = -1;
    double next_serial_try = 0;
    double hello_since = 0; /* the first HELLO on the cable since it was opened, 0: none yet */
    serial_parser_t sp = {.log = fopen(SERIAL_LOG, "w")};
    setvbuf(stdout, NULL, _IOLBF, 0);

    snd_seq_t *seq;
    if (snd_seq_open(&seq, "default", SND_SEQ_OPEN_OUTPUT, 0) < 0) {
        fprintf(stderr, "can't open the ALSA sequencer\n");
        return 1;
    }
    snd_seq_set_client_name(seq, "Chicco Piano");
    int port = snd_seq_create_simple_port(seq, "Chicco Piano WiFi",
                                          SND_SEQ_PORT_CAP_READ | SND_SEQ_PORT_CAP_SUBS_READ,
                                          SND_SEQ_PORT_TYPE_MIDI_GENERIC | SND_SEQ_PORT_TYPE_APPLICATION);
    decks_out_t decks = {.seq = seq};
    for (int d = 0; d < DECKS; d++) {
        decks.port[d] = snd_seq_create_simple_port(
            seq, d ? "Deck B" : "Deck A", SND_SEQ_PORT_CAP_READ | SND_SEQ_PORT_CAP_SUBS_READ,
            SND_SEQ_PORT_TYPE_MIDI_GENERIC | SND_SEQ_PORT_TYPE_APPLICATION);
    }
    deck_player_init();
    snd_midi_event_t *parser;
    snd_midi_event_new(16, &parser);
    decks.parser = parser;

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in any = {.sin_family = AF_INET, .sin_addr.s_addr = htonl(INADDR_ANY)};
    bind(sock, (struct sockaddr *)&any, sizeof(any)); /* any free port: the toy replies to it */

    struct sockaddr_in toy;
    bool have_toy = false;
    double next_hello = 0, last_data = -10;
    bool listening = false;
    double started = now_s();
    int last_via = 0;
    int64_t polled = now_us(); /* when the last wait ended: the loop's own work is timed from it */

    pthread_t resolver;
    pthread_create(&resolver, NULL, resolve_thread, (void *)host);
    pthread_t desk;
    if (pipe(desk_pipe) == 0) pthread_create(&desk, NULL, desk_thread, NULL);
    int scope = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in local = {
        .sin_family = AF_INET, .sin_port = htons(SCOPE_PORT), .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
    if (bind(scope, (struct sockaddr *)&local, sizeof(local)) != 0) {
        printf("scope: port %d busy, no wave on the toy\n", SCOPE_PORT);
        close(scope);
        scope = -1;
    }
    printf("bridge up, looking for %s\n", host);
    while (true) {
        double t = now_s();
        if (t >= next_hello) {
            next_hello = t + 1.0;
            if (t - spectrum.sent >= 0.9) spectrum_out(t);
            pthread_mutex_lock(&found_lock);
            if (found_any) {
                toy = found_addr;
                have_toy = true;
            }
            pthread_mutex_unlock(&found_lock);
            bool now_listening = t - started >= HELLO_QUIET_S && synth_listening(seq, port);
            if (now_listening != listening) {
                listening = now_listening;
                printf(listening ? "synth connected: saying HELLO\n" : "no synth on the port: HELLO held\n");
            }
            if (have_toy && listening) {
                sendto(sock, "HELLO", 5, 0, (struct sockaddr *)&toy, sizeof(toy));
            }
            /* The first opening after a plug-in can come up garbled both ways: junk or nothing from the toy, and
             * it never hears HELLO. A second opening is fine (2026-12-23, a CP2102). A good toy answers the
             * first HELLO at once, with its settings. */
            if (ser >= 0 && !sp.heard && hello_since > 0 && t - hello_since >= CABLE_DEAF_S) {
                printf("cable: no sense from the toy, opening it again\n");
                tcflush(ser, TCIOFLUSH); /* or close() waits for what can't be sent */
                close(ser);
                ser = -1;
                next_serial_try = 0;
            }
            if (serial_path && ser < 0 && t >= next_serial_try) {
                next_serial_try = t + 2.0;
                ser = serial_open(serial_path);
                sp.heard = false;
                sp.want = 0;
                sp.line_n = 0;
                hello_since = 0;
                if (ser >= 0) printf("cable: %s open\n", serial_path);
            }
            if (ser >= 0 && listening && write(ser, "HELLO\n", 6) != 6) {
                printf("cable: gone\n");
                close(ser);
                ser = -1;
            }
            if (ser >= 0 && listening && hello_since <= 0) hello_since = t;
        }

        /* Wake for the next due message, or the next HELLO. */
        int64_t wait = (int64_t)((next_hello - t) * 1e6);
        int64_t now = now_us();
        for (int i = 0; i < n_pending; i++) {
            if (pending[i].at - now < wait) wait = pending[i].at - now;
        }
        int64_t deck_next = deck_player_next();
        if (deck_next != INT64_MAX && deck_next - toy_now() < wait) wait = deck_next - toy_now();
        if (wait < 0) wait = 0;
        struct timespec timeout = {.tv_sec = wait / 1000000, .tv_nsec = (wait % 1000000) * 1000};
        struct pollfd pfd[4] = {{.fd = sock, .events = POLLIN},
                                {.fd = ser, .events = POLLIN},
                                {.fd = desk_pipe[0], .events = POLLIN},
                                {.fd = scope, .events = POLLIN}};
        int64_t busy = now_us() - polled; /* the whole pass since the last wait */
        if (busy > STALL_US) {            /* the bridge itself held everything up */
            printf("bridge busy %lld ms\n", (long long)busy / 1000);
        }
        int64_t wake_by = now_us() + wait;
        if (ser < 0) pfd[1].fd = -1; /* ignored by poll */
        int ready = ppoll(pfd, 4, &timeout, NULL);
        polled = now_us();
        if (polled - wake_by > STALL_US) { /* the PC didn't run the bridge in time */
            printf("bridge woke %lld ms late\n", (long long)(polled - wake_by) / 1000);
        }
        play_due(seq, port, parser);
        deck_player_run(toy_now(), deck_out, &decks);
        if (ready > 0
            && (pfd[2].revents & POLLIN)) { /* the desk: the mix to the synth, the rest down the cable */
            uint8_t msgs[3 * 64];
            ssize_t got = read(desk_pipe[0], msgs, sizeof(msgs));
            for (ssize_t i = 0; i + 2 < got; i += 3) {
                if (desk_mix(&decks, msgs + i)) continue;
                char line[24];
                int n =
                    snprintf(line, sizeof(line), "DESK %02x %02x %02x\n", msgs[i], msgs[i + 1], msgs[i + 2]);
                if (ser >= 0 && write(ser, line, (size_t)n) != n) printf("cable: desk line lost\n");
            }
        }
        if (ready > 0 && scope >= 0 && (pfd[3].revents & POLLIN)) { /* a wave for the Scope screen */
            char line[400];
            ssize_t got = recv(scope, line, sizeof(line) - 1, 0);
            if (got > 0) spectrum_line(line, got, now_s());
            if (got > 0 && ser >= 0 && listening) {
                line[got++] = '\n';
                if (write(ser, line, (size_t)got) != got) printf("cable: scope line lost\n");
            }
        }
        if (ready <= 0) {
            continue;
        }
        /* Packets that came in now: from the cable (any number) and one from WiFi. */
        uint8_t pkts[64][16];
        int lens[64], n_pkts = 0, n_cable = 0;
        if (ser >= 0 && (pfd[1].revents & (POLLERR | POLLHUP))) {
            printf("cable: gone\n");
            close(ser);
            ser = -1;
        } else if (ser >= 0 && (pfd[1].revents & POLLIN)) {
            uint8_t raw[512];
            ssize_t got = read(ser, raw, sizeof(raw));
            for (ssize_t i = 0; i < got; i++) {
                int len = serial_feed(&sp, raw[i]);
                if (len && n_pkts < 63) {
                    memcpy(pkts[n_pkts], sp.buf, len);
                    lens[n_pkts++] = len;
                }
            }
        }
        n_cable = n_pkts;
        if (pfd[0].revents & POLLIN) {
            struct sockaddr_in from;
            socklen_t from_len = sizeof(from);
            ssize_t got =
                recvfrom(sock, pkts[n_pkts], sizeof(pkts[0]), 0, (struct sockaddr *)&from, &from_len);
            if (got >= HEADER + 1) {
                lens[n_pkts++] = (int)got;
                if (now_s() - last_data > 5.0) { /* first data, or after a quiet spell */
                    printf("toy at %s\n", inet_ntoa(from.sin_addr));
                }
                last_data = now_s();
            }
        }
        for (int k = 0; k < n_pkts; k++) {
            const uint8_t *buf = pkts[k];
            ssize_t n = lens[k];
            int64_t arrived = now_us();
            /* Every copy is a clock sample. */
            int64_t sent = clock_map((uint32_t)buf[2] << 24 | buf[3] << 16 | buf[4] << 8 | buf[5], arrived);
            if (clk.restarted) { /* the toy knows of no songs on its decks now */
                clk.restarted = false;
                any_seen = false; /* its numbers start at 0 again: not copies of the old ones */
                deck_player_reset(deck_out, &decks);
            }
            uint16_t sq = (uint16_t)(buf[0] << 8 | buf[1]);
            if (is_copy(sq)) {
                /* A late one's other copy: together = the PC held both, much later = the cable was fine */
                for (int i = 0; i < LATE_KEPT; i++) {
                    if (late_seq[i].at && late_seq[i].seq == sq) {
                        printf("  its other copy came %lld ms after (seq %u)\n",
                               (long long)(arrived - late_seq[i].at) / 1000, sq);
                        late_seq[i].at = 0;
                    }
                }
                continue;
            }
            int via = k < n_cable ? 1 : 2; /* which way this one came first */
            if (via != last_via) {
                printf("playing what comes over %s\n", via == 1 ? "the cable" : "WiFi");
                last_via = via;
            }

            int delay = (buf[6] << 8 | buf[7]) * 100;
            int len = (int)n - HEADER;
            const uint8_t *msg = &buf[HEADER];
            deck_player_heard(clk.sent + delay, msg, len);
            bool note_on = len == 3 && (msg[0] & 0xf0) == 0x90 && msg[2];
            if (delay == 0 || len > 3) {
                /* A live key: how much slower than the fastest recent packet it came. */
                if (note_on && arrived - sent > SLOW_KEY_US) {
                    printf("slow key: %lld ms (ch %d note %d)\n", (long long)(arrived - sent) / 1000,
                           (msg[0] & 15) + 1, msg[1]);
                }
                play(seq, port, parser, msg, len);
                continue;
            }
            int64_t at = sent + delay;
            if (at <= arrived) { /* the head start wasn't enough: plays now, late */
                printf("late: %lld ms after its time (ch %d %s %d, over %s)\n",
                       (long long)(arrived - at) / 1000, (msg[0] & 15) + 1, note_on ? "note" : "msg",
                       len > 1 ? msg[1] : 0, via == 1 ? "the cable" : "WiFi");
                late_seq[late_next] = (late_t){sq, arrived};
                late_next = (late_next + 1) % LATE_KEPT;
            }
            if (at <= arrived || n_pending == PENDING) {
                play(seq, port, parser, msg, len);
            } else {
                pending_t *p = &pending[n_pending++];
                p->at = at;
                p->order = order++;
                memcpy(p->msg, msg, len);
                p->len = len;
            }
        }
    }
}
