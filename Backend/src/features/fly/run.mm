#include "dm.hpp"
#include <csignal>

namespace fly {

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

    while (background || running) {
        bool focused = input::focused(pid);

        // these will be changeable keybinds later in the ui
        bool keys[] = { // https://eastmanreference.com/complete-list-of-applescript-key-codes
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
