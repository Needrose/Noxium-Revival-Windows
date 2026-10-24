#import <Cocoa/Cocoa.h>
#include "dm.hpp"
#include <chrono>
#include <csignal>

namespace freecam {

static volatile sig_atomic_t running = 1;

static void quit(int) {
    running = 0;
}

int run(bool background) {
    pid_t pid = 0;
    if (pid_for_task(memory::machTask(), &pid) != KERN_SUCCESS)
        return 1;

    if (!background)
        std::signal(SIGINT, quit);

    auto last = std::chrono::steady_clock::now();

    while (background || running) {
        @autoreleasepool {
            [[NSRunLoop currentRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:0.001]];

            auto now = std::chrono::steady_clock::now();
            float seconds = std::chrono::duration<float>(now - last).count();
            last = now;

            auto app = [NSWorkspace sharedWorkspace].frontmostApplication;
            float x = 0;
            float y = 0;
            float z = 0;

            if (app.processIdentifier == pid) {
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
