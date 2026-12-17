#include <cassert>
#include "applet_mitm_inplace.hpp"

int main() {
    constexpr uint64_t fences[] = {UINT64_C(27) << 32, UINT64_C(28) << 32, UINT64_C(192) << 32};
    static_assert(inplace::LegacyReady(true, true, 2, fences));
    static_assert(!inplace::LegacyReady(false, true, 2, fences));
    static_assert(!inplace::LegacyReady(true, false, 1, fences));
    static_assert(!inplace::LegacyReady(true, true, 0, fences));
    static_assert(!inplace::LegacyReady(true, true, 3, fences));
    static_assert(!inplace::LegacyReady(true, true, 5, fences));
    inplace::Retry slots[2] = {};
    auto &r = slots[0];
    const unsigned waits[] = {3, 15, 60};
    for (unsigned wait : waits) {
        assert(r.Try());
        r.Failed();
        for (unsigned i = 0; i < wait; ++i) {
            assert(!r.Try());
            assert(slots[1].Try());
        }
    }
    assert(r.Try());
    r.Failed();
    for (int i = 0; i < 1000; ++i) { assert(!r.Try()); }
    assert(slots[1].Try());

    inplace::Retry fresh;
    assert(fresh.Try());
    fresh.Failed();
    for (int i = 0; i < 3; ++i) { assert(!fresh.Try()); }
    assert(fresh.Try());
    fresh.Success();
    assert(fresh.Try() && fresh.failures == 0);

    // Xenoblade 2's second slot and the top of the 32-bit VIC address space.
    static_assert(inplace::Fits(0x10000000, 0x3e0000, 3932160));
    static_assert(!inplace::Fits(0, 0x10000, 3932160));
    static_assert(!inplace::Fits(1, 0, 0));
    static_assert(inplace::Fits(0xffffe000, 4096, 4096));
    static_assert(!inplace::Fits(0xffffe001, 4096, 4096));
    static_assert(!inplace::Fits(0xfffff000, 4096, 4096));
}
