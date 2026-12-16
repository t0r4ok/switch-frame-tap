#pragma once
#include <stdint.h>

namespace usb_quality {
    constexpr bool Fits(unsigned bytes, unsigned stage, unsigned arena) {
        return bytes && bytes <= stage && bytes <= arena;
    }

    // Measured at video handoff, before posting the next transfer. Require
    // consecutive busy windows so one large IDR cannot change the picture.
    struct Control {
        uint8_t target, current;
        uint64_t start_ns = 0, good_ns = 0, bytes = 0;
        unsigned frames = 0, late = 0, busy = 0, changes = 0;
        const char *reason = "";
        explicit Control(uint8_t q) : target(q), current(q) {}

        uint8_t predicted() const {
            return current + (current == 20 ? 2 : current >= 16 ? 1 : 0);
        }
        void change(uint8_t q, const char *why) {
            if (current != q) { ++changes; current = q; reason = why; }
            busy = 0; good_ns = 0;
        }
        void overflow() { change(20, "encoder recovery"); }
        void sample(uint64_t now, unsigned size, uint64_t wait_ns) {
            if (!start_ns || now - start_ns > 2000000000ULL) {
                start_ns = now; frames = late = busy = 0; good_ns = bytes = 0;
                return;
            }
            bytes += size;
            if (wait_ns >= 2000000) { ++late; }
            if (++frames < 15) { return; }
            const auto dt = now - start_ns;
            // bytes * 8000 / nanoseconds = Mbps.
            if (late >= 3 || bytes * 8000 > 120 * dt) {
                good_ns = 0;
                if (++busy >= 2) {
                    change(current >= 18 ? 20 : current + 2, late >= 3 ? "USB waits" : "120 Mbps budget");
                }
            } else {
                busy = 0;
                if (!late && bytes * 8000 < 90 * dt) {
                    good_ns += dt;
                    if (current > target && good_ns >= 2000000000ULL) { change(current - 1, "headroom"); }
                } else { good_ns = 0; }
            }
            start_ns = now; frames = late = 0; bytes = 0;
        }
    };

    // Quarter-ms bins, then 1 ms bins above 16 ms. Last bin is overflow.
    struct Timing {
        uint16_t bins[128] = {};
        uint32_t count = 0, peak = 0;
        uint64_t sum = 0;
        void add(uint64_t ns) {
            const uint32_t us = ns / 1000;
            const auto bin = us < 16000 ? us / 250 : 64 + (us - 16000) / 1000;
            ++bins[bin < 127 ? bin : 127]; ++count; sum += us;
            if (us > peak) { peak = us; }
        }
        unsigned mean() const { return count ? sum / count : 0; }
        unsigned p95() const {
            unsigned n = 0;
            for (unsigned i = 0; i < 127; ++i) {
                n += bins[i];
                if (n * 100 >= count * 95) {
                    const unsigned bound = i < 64 ? (i + 1) * 250 : 16000 + (i - 63) * 1000;
                    return peak < bound ? peak : bound;
                }
            }
            return peak;
        }
    };
}
