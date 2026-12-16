// g++ -std=c++20 -O2 -Wall -Wextra -pthread -I../source live_connection_test.cpp -o live_connection_test
#include "applet_mitm_armfile.hpp"
#include "live_connection.hpp"
#include <cassert>
#include <thread>

using namespace sft::connection;
namespace af = ams::mitm::applet::armfile;

int main() {
    const unsigned modes[] = {Usb, Webcam, Raw, Network};
    for (int i = 0; i < 4; ++i) {
        char ini[80], arm[512];
        const int n = std::snprintf(ini, sizeof(ini), "connection = %s\n", Keys[i]);
        const size_t len = af::BuildReleaseArm(ini, n, arm, sizeof(arm));
        auto has = [&](const char *k) { return af::Contains(arm, len, k); };
        const auto dest = FromTokens(has("net"), has("uvc"), has("uvcraw"));
        assert(dest == modes[i] && Index(dest | Supported | Failed | Switching | 4 | 112) == i);
        assert(has("usb") != has("net"));
        // The saved USB preset survives a mode change, but must only take
        // effect on the viewer transport. An explicit QP overrides it.
        for (const char *preset : {"maximum", "ultra"}) {
            const int size = std::snprintf(ini, sizeof(ini), "quality = %s\nnetwork = 1\nconnection = %s\n", preset, Keys[i]);
            const auto used = af::BuildReleaseArm(ini, size, arm, sizeof(arm));
            assert(af::Contains(arm, used, "usbquality") == (dest == Usb));
            assert(af::Number(arm, used, "nvqp", 0) == (dest == Usb ? (*preset == 'm' ? 14u : 16u) : 20u));
            const int extra = std::snprintf(ini + size, sizeof(ini) - size, "qp = 18\n");
            const auto manual = af::BuildReleaseArm(ini, size + extra, arm, sizeof(arm));
            assert(!af::Contains(arm, manual, "usbquality") && af::Number(arm, manual, "nvqp", 0) == 18);
        }
        for (auto src : modes) {
            assert(Next(src, dest, true, true, false) == (src == dest ? Step::Keep : Step::Drain));
            assert(Next(src, dest, false, true, false) == Step::Drain);
            assert(Next(src | Switching, dest, true, true, false) == Step::Drain);
            assert(Next(src | Failed, dest, true, false, false) == (src == dest ? Step::Keep : Step::Drain));
        }
        assert(Next(dest, dest, false, false, true) == Step::Keep);
        assert(Next(dest, dest, true, false, false) == Step::Open);
        assert(Next(dest | Failed, dest, true, false, true) == Step::Drain);
        assert(Next(dest | Failed, dest, false, false, false) == Step::Drain);
    }

    Gate gate;
    assert(gate.Stop());
    gate.Start();
    gate.Park(); // an idle worker cannot acknowledge a still-running transport
    assert(gate.Active());
    assert(!gate.Stop() && !gate.Active());
    assert(!gate.Stop()); // repeating the request cannot force teardown
    gate.Park();
    assert(gate.Stop());

    std::atomic<bool> done{false};
    int resource = 0;
    std::thread worker([&] {
        while (!done.load()) {
            if (gate.Active()) {
                assert(resource == 1);
                resource = 2;
                while (gate.Active()) { std::this_thread::yield(); }
            }
            gate.Park();
        }
    });
    for (int i = 0; i < 10000; ++i) {
        resource = 1;
        gate.Start();
        if (i % 2 == 0) { std::this_thread::yield(); }
        while (!gate.Stop()) { std::this_thread::yield(); }
        assert(resource == 1 || resource == 2);
        resource = 0;
    }
    done = true;
    worker.join();
    std::puts("OK: 4 config modes, 16 transitions, failure/off paths, 10000 stop handoffs");
}
