#include "audio-buffer.h"
#include <assert.h>

int main(void) {
    AudioBuffer b;
    for (unsigned mode = 0; mode <= AB_LEGACY; ++mode) {
        for (unsigned fps = 30; fps <= 60; fps += 30) {
            ab_reset(&b, mode);
            assert(b.target == ab_limits[mode].start);
            for (unsigned i = 0; i < fps * 12; ++i) {
                unsigned now = i * 1000 / fps;
                assert(!ab_break(&b, i, now));
                ab_packet(&b, i, now, 48000 / fps, 15, 0);
                assert(!b.speed && b.target >= ab_limits[mode].min_ms);
            }
            assert(b.jitter <= 1 && b.target <= ab_limits[mode].start + 10);
            assert(ab_break(&b, 0, 12000) && ab_break(&b, 1000, 13000));
            for (unsigned i = 0; i < 30; ++i) {
                ab_packet(&b, 1000+i, 12000+i*40+(i%2)*30, 1920, 0, 1);
                assert(b.target <= ab_limits[mode].max_ms);
            }
            assert(b.target == ab_limits[mode].max_ms && b.jitter > 0);
            for (unsigned i = 0; i < 900; ++i)
                ab_packet(&b, 1100+i, 13200+i*20, 960, 180, 0);
            if (mode == AB_LEGACY) assert(b.target == 160 && !b.speed);
            else assert(b.target < ab_limits[mode].max_ms && b.speed > 0 && b.speed <= 100);
            ab_reset(&b, mode);
            assert(!b.speed && !b.count && !b.jitter && !ab_break(&b, 0, 0));
        }
    }
    uint8_t src[6400], original[6400], out[6400];
    for (unsigned i = 0; i < 1600; ++i) {
        src[4*i] = i & 255; src[4*i+1] = i >> 8;
        src[4*i+2] = 0; src[4*i+3] = 128;
    }
    memcpy(original, src, sizeof(src));
    for (unsigned i = 1; i <= 1600; ++i) {
        unsigned n = ab_shorten(src, i, 100, out);
        assert(n <= i && n * 101 >= i * 100);
        assert(!memcmp(src, out, 4) && !memcmp(src+4*(i-1), out+4*(n-1), 4));
        for (unsigned j = 0; j < n; ++j) assert(!out[4*j+2] && out[4*j+3] == 128);
    }
    assert(!memcmp(original, src, sizeof(src)));
    return 0;
}
