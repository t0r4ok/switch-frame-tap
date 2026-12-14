#pragma once
#include <atomic>

namespace sft::connection {
    // Existing GetStatus.reserved3 layout. Bits 4..6 belong to other features.
    enum Mode : unsigned { Usb = 0, Webcam = 1, Network = 2, Raw = 9 };
    constexpr unsigned Mask = 11, Supported = 128, Switching = 256, Failed = 512;
    constexpr Mode FromTokens(bool net, bool uvc, bool raw) {
        return net ? Network : !uvc ? Usb : raw ? Raw : Webcam;
    }

    constexpr int Index(unsigned status) {
        return (status & Network) ? 3 : !(status & Webcam) ? 0 : (status & 8) ? 2 : 1;
    }
    constexpr const char *Keys[] = { "usb", "webcam", "webcam-any", "network" };
    constexpr const char *Labels[] = { "USB viewer", "Webcam OBS", "Webcam NV12", "Network" };

    enum class Step { Keep, Drain, Open };
    constexpr Step Next(unsigned state, unsigned target, bool enabled, bool open, bool retry) {
        // Finish a started drain even when the user has selected the old mode again.
        if ((state & Switching) || (state & Mask) != target) { return Step::Drain; }
        if (!enabled) { return (open || (state & Failed)) ? Step::Drain : Step::Keep; }
        if (state & Failed) { return retry ? Step::Drain : Step::Keep; }
        return open ? Step::Keep : Step::Open;
    }

    // One controller and one worker. Only the worker acknowledges Stop, after
    // releasing its endpoints/sockets. Stop is polled between stream sessions.
    class Gate {
        enum Phase { Idle, Running, Stopping };
        std::atomic<Phase> phase{Idle};
    public:
        void Start() { phase.store(Running); }
        bool Active() const { return phase.load() == Running; }
        bool Stop() {
            Phase expected = Running;
            phase.compare_exchange_strong(expected, Stopping);
            return phase.load() == Idle;
        }
        void Park() {
            Phase expected = Stopping;
            phase.compare_exchange_strong(expected, Idle);
        }
    };
}
