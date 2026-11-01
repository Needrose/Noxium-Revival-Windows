#import <Cocoa/Cocoa.h>
#include "dm.hpp"
#include <chrono>
#include <csignal>
#include <thread>

namespace freecam {

static volatile sig_atomic_t running = 1;

static void quit(int) {
    running = 0;
}

int run(bool background) {
    if (!background)
        std::signal(SIGINT, quit);

    auto last = std::chrono::steady_clock::now();
    bool wasOn = false;

    while (background || running) {
        @autoreleasepool {
            if (!features::on(features::Name::Freecam)) {
                if (wasOn)
                    reset();
                wasOn = false;
                last = std::chrono::steady_clock::now();
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
                continue;
            }

            wasOn = true;
            auto now = std::chrono::steady_clock::now();
            float seconds = std::chrono::duration<float>(now - last).count();
            last = now;

            float x = 0;
            float y = 0;
            float z = 0;

            if (input::focused()) {
                x = input::key(config::settings.flyRight) - input::key(config::settings.flyLeft);
                y = input::key(config::settings.flyUp) - input::key(config::settings.flyDown);
                z = input::key(config::settings.flyForward) - input::key(config::settings.flyBackward);
            }

            update(x, y, z, seconds);
        }
    }

    reset();
    return 0;
}

}
