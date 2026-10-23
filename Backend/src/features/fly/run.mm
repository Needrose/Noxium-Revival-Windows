#include <ApplicationServices/ApplicationServices.h>
#include "dm.hpp"
#include <chrono>
#include <csignal>

namespace fly {

static bool key(CGKeyCode code) {
    return CGEventSourceKeyState(kCGEventSourceStateHIDSystemState, code);
}

static pid_t frontProcess() {
    ProcessSerialNumber process{};
    pid_t pid = 0;

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
    if (GetFrontProcess(&process) != noErr)
        return 0;
    if (GetProcessPID(&process, &pid) != noErr)
        return 0;
#pragma clang diagnostic pop

    return pid;
}

static volatile sig_atomic_t running = 1;

static void quit(int) {
    running = 0;
}

int run(bool background) {
    pid_t pid = 0;
    if (pid_for_task(memory::machTask(), &pid) != KERN_SUCCESS)
        return 1;

    bool focused = false;
    auto nextCheck = std::chrono::steady_clock::time_point{};
    if (!background)
        std::signal(SIGINT, quit);

    while (background || running) {
        auto now = std::chrono::steady_clock::now();
        if (now >= nextCheck) {
            focused = frontProcess() == pid;
            nextCheck = now + std::chrono::milliseconds(5);
        }

        // these will be changeable keybinds later in the ui
        bool keys[] = { // https://eastmanreference.com/complete-list-of-applescript-key-codes
            focused && key(config::settings.flyForward),
            focused && key(config::settings.flyLeft),
            focused && key(config::settings.flyBackward),
            focused && key(config::settings.flyRight),
            focused && key(config::settings.flyUp),
            focused && key(config::settings.flyDown)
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
