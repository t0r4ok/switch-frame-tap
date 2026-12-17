#pragma once
#include <stdint.h>
#include <string.h>

enum { AB_LOW, AB_BALANCED, AB_STABLE, AB_LEGACY };
static const struct { unsigned start, min_ms, max_ms; } ab_limits[] = {
    {30,20,60}, {50,40,100}, {80,60,180}, {40,40,160}
};

typedef struct {
    unsigned mode, target, jitter, speed, count, head;
    uint64_t last, dry, next_decay;
    uint32_t seq;
    struct { uint64_t time; unsigned gap, error; } samples[256];
} AudioBuffer;

static void ab_reset(AudioBuffer *b, unsigned mode) {
    memset(b, 0, sizeof(*b));
    b->mode = mode;
    b->target = ab_limits[mode].start;
}

// A fresh sequence or a long pause cannot teach us steady-state jitter.
static int ab_break(const AudioBuffer *b, uint32_t seq, uint64_t now) {
    return b->next_decay && (now - b->last >= 500 ||
        (seq == 0 && b->seq != 0 && b->seq != UINT32_MAX));
}

// All durations in ms. The queue is sampled just before this packet.
static void ab_packet(AudioBuffer *b, uint32_t seq, uint64_t now,
                      unsigned frames, unsigned queued, int dry) {
    const unsigned mode = b->mode, limit = ab_limits[mode].max_ms;
    const unsigned duration = (frames + 24) / 48;
    if (b->next_decay) {
        const unsigned gap = (unsigned)(now - b->last);
        const unsigned i = b->head++ % 256;
        b->samples[i].time = now;
        b->samples[i].gap = gap;
        b->samples[i].error = gap > duration ? gap - duration : duration - gap;
        if (b->count < 256) ++b->count;
    } else b->next_decay = now + 5000;
    b->last = now;
    b->seq = seq;
    unsigned gaps = 0, errors = 0, k = 0;
    for (; k < b->count; ++k) {
        unsigned i = (b->head - 1 - k) % 256;
        if (now - b->samples[i].time >= 2000) break;
        gaps += b->samples[i].gap;
        errors += b->samples[i].error;
    }
    b->count = k;
    b->jitter = k ? errors / k : 0;
    if (mode == AB_LEGACY) {
        if (b->target > 40 && now - b->dry > 60000) {
            b->target -= 10;
            b->dry = now;
        }
        if (dry) {
            if (b->target < 160 && now - b->dry < 30000) b->target += 20;
            b->dry = now;
        }
        return;
    }
    unsigned floor_ms = ab_limits[mode].min_ms;
    // Allow one packet plus one 512-frame SDL device period and jitter.
    if (k >= 8) {
        unsigned need = gaps / k + (mode == AB_LOW ? 5 : 11) + b->jitter * 2;
        if (need > floor_ms) floor_ms = need;
    }
    if (dry) {
        b->target += 10;
        b->next_decay = now + 5000;
    } else if (now >= b->next_decay) {
        b->target -= 5;
        b->next_decay = now + 2000;
    }
    if (b->target < floor_ms) b->target = floor_ms;
    if (b->target > limit) b->target = limit;
    unsigned after = queued + duration;
    b->speed = queued > 15 && after > b->target + 10 ?
        (after > b->target + 30 ? 100 : 50) : 0; // hundredths of one percent
}

// Shorten only the playback copy, keeping the stereo channels in phase.
// Each packet retains its endpoints. No extra frame of lookahead.
static unsigned ab_shorten(const uint8_t *src, unsigned frames, unsigned speed, uint8_t *out) {
    unsigned size = (frames * 10000u + 9999u + speed) / (10000u + speed);
    if (size < 2) size = frames;
    for (unsigned i = 0; i < size; ++i) {
        const unsigned den = size > 1 ? size - 1 : 1;
        const unsigned pos = i * (frames - 1), j = pos / den, frac = pos % den;
        for (unsigned ch = 0; ch < 4; ch += 2) {
            const uint8_t *p = src + j * 4 + ch;
            int a = (int16_t)(p[0] | p[1] << 8);
            int b = frac ? (int16_t)(p[4] | p[5] << 8) : a;
            uint16_t x = (uint16_t)(a + (b - a) * (int)frac / (int)den);
            out[i * 4 + ch] = (uint8_t)x;
            out[i * 4 + ch + 1] = (uint8_t)(x >> 8);
        }
    }
    return size;
}
