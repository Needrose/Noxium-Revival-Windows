#include "dm.hpp"
#include <chrono>
#include <csignal>
#include <thread>

namespace fly {

static volatile sig_atomic_t running = 1;

static void quit(int) {
    running = 0;
}

int run(bool background) {
    if (!background)
        std::signal(SIGINT, quit);

    bool wasOn = false;
    while (background || running) {
        if (!features::on(features::Name::Fly)) {
            if (wasOn)
                reset();
            wasOn = false;
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            continue;
        }

        wasOn = true;
        bool focused = input::focused();
        bool keys[] = {
            focused && input::key(config::settings.flyForward),
            focused && input::key(config::settings.flyLeft),
            focused && input::key(config::settings.flyBackward),
            focused && input::key(config::settings.flyRight),
            focused && input::key(config::settings.flyUp),
            focused && input::key(config::settings.flyDown)
        };

        float x = keys[3] - keys[1];
        float y = keys[4] - keys[5];
        float z = keys[0] - keys[2];
        update(x, y, z);
    }

    reset();
    return 0;
}

}
