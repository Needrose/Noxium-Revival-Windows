#import <Cocoa/Cocoa.h>
#import <ApplicationServices/ApplicationServices.h>
#include "dm.hpp"
#include <chrono>

namespace input {

static pid_t front = 0;
static auto next = std::chrono::steady_clock::time_point{};

bool key(int code) {
    return CGEventSourceKeyState(kCGEventSourceStateHIDSystemState, static_cast<CGKeyCode>(code));
}

bool focused(pid_t wanted) {
    auto now = std::chrono::steady_clock::now();
    if (now >= next) {
        auto app = [NSWorkspace sharedWorkspace].frontmostApplication;
        front = app ? app.processIdentifier : 0;
        next = now + std::chrono::milliseconds(5);
    }

    return front == wanted;
}

}
