#include "applet_mitm_usb_quality.hpp"
#include <cassert>
#include <initializer_list>

int main() {
    static_assert(usb_quality::Fits(88790, 0x220000, 0x160000));
    static_assert(!usb_quality::Fits(0, 100, 100));
    static_assert(!usb_quality::Fits(101, 100, 110));
    static_assert(!usb_quality::Fits(101, 110, 100));
    for (unsigned q : {14u, 16u}) {
        usb_quality::Control c(q);
        assert(c.predicted() == (q == 14 ? 14 : 17));
        uint64_t now = 1;
        auto frames = [&](unsigned n, unsigned bytes, unsigned wait) {
            for (unsigned i = 0; i < n; ++i) {
                c.sample(now, bytes, wait);
                now += 33333334;
            }
        };
        frames(1, 100000, 0);
        frames(1, 1400000, 10000000);
        frames(14, 490000, 0);
        frames(15, 100000, 0);
        assert(c.current == q);
        frames(30, 600000, 0);
        assert(c.current == q + 2);
        frames(120, 100000, 4000000);
        assert(c.current == 20 && c.predicted() == 22);
        frames(45, 100000, 0);
        assert(c.current == 20);
        frames(15, 100000, 0);
        assert(c.current == 19);
        frames(600, 100000, 0);
        assert(c.current == q);
        c.overflow();
        assert(c.current == 20);
    }
    usb_quality::Timing h;
    for (int i = 0; i < 95; ++i) h.add(25811000);
    for (int i = 0; i < 5; ++i) h.add(95000000);
    assert(h.p95() == 26000 && h.peak == 95000 && h.mean() == 29270);
}
