#pragma once
#include <stdint.h>

namespace inplace {
    constexpr bool LegacyReady(bool coherent, bool fresh, unsigned n, const uint64_t *fences) {
        if (!coherent || !fresh || !n || n > 4) return false;
        for (unsigned i = 0; i < n; ++i) {
            if ((fences[i] >> 32) >= 192) return false;
        }
        return true;
    }

    enum Copy { Required, MissingId, Cooldown, Failed, Count };

    // Count opportunities for this slot only. Other slots can have different
    // nvmap objects. Stop after four consecutive failures until reattach.
    struct Retry {
        unsigned failures = 0, skip = 0;

        bool Try() {
            if (failures >= 4) { return false; }
            if (skip) { --skip; return false; }
            return true;
        }

        void Failed() {
            ++failures;
            skip = failures == 1 ? 3 : failures == 2 ? 15 : failures == 3 ? 60 : 0;
        }

        void Success() { failures = skip = 0; }
    };

    constexpr bool Fits(uint32_t base, uint32_t offset, uint32_t bytes) {
        return base && bytes && static_cast<uint64_t>(base) + offset + bytes <= UINT64_C(0x100000000);
    }
}
