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

int run() {
    if (!memory::attach())
        return 1;

    pid_t pid = 0;
    if (pid_for_task(memory::machTask(), &pid) != KERN_SUCCESS)
        return 1;

    bool focused = false;
    auto nextCheck = std::chrono::steady_clock::time_point{};
    std::signal(SIGINT, quit);

    while (running) {
        auto now = std::chrono::steady_clock::now();
        if (now >= nextCheck) {
            focused = frontProcess() == pid;
            nextCheck = now + std::chrono::milliseconds(5);
        }

        // these will be changeable keybinds later in the ui
        bool keys[] = { // https://eastmanreference.com/complete-list-of-applescript-key-codes
            focused && key(13), // W
            focused && key(0), // A
            focused && key(1), // S
            focused && key(2), // D
            focused && key(49), // SPACE
            focused && key(59) // CTRL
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
