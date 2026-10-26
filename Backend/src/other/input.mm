#import <Cocoa/Cocoa.h>
#import <ApplicationServices/ApplicationServices.h>
#include "dm.hpp"
#include <array>
#include <atomic>
#include <chrono>
#include <mutex>
#include <thread>

namespace input {

static std::array<std::atomic_bool, 128> presses{};
static std::atomic_bool active = false;
static std::mutex focusLock;
static auto check = std::chrono::steady_clock::time_point{};

static CGEventRef keyEvent(CGEventTapProxy, CGEventType type, CGEventRef event, void*) {
    if (type != kCGEventKeyDown)
        return event;
    if (CGEventGetIntegerValueField(event, kCGKeyboardEventAutorepeat))
        return event;

    auto code = static_cast<size_t>(CGEventGetIntegerValueField(event, kCGKeyboardEventKeycode));
    if (code < presses.size())
        presses[code] = true;

    return event;
}

static void listen() {
    auto tap = CGEventTapCreate(kCGSessionEventTap, kCGHeadInsertEventTap, kCGEventTapOptionListenOnly, CGEventMaskBit(kCGEventKeyDown), keyEvent, nullptr);
    if (!tap)
        return;

    auto source = CFMachPortCreateRunLoopSource(nullptr, tap, 0);
    CFRunLoopAddSource(CFRunLoopGetCurrent(), source, kCFRunLoopCommonModes);
    CGEventTapEnable(tap, true);
    CFRunLoopRun();
}

static void start() {
    static bool started = false;
    if (started)
        return;

    started = true;
    std::thread(listen).detach();
}

bool key(int code) {
    return CGEventSourceKeyState(kCGEventSourceStateHIDSystemState, static_cast<CGKeyCode>(code));
}

bool button(int code) {
    return CGEventSourceButtonState(kCGEventSourceStateCombinedSessionState, static_cast<CGMouseButton>(code));
}

bool pressed(int code) {
    if (code < 0 || code >= 128)
        return false;

    start();
    return presses[code].exchange(false);
}

bool focused() {
    @autoreleasepool {
        std::lock_guard<std::mutex> guard(focusLock);
        auto now = std::chrono::steady_clock::now();
        if (now < check)
            return active.load();

        check = now + std::chrono::milliseconds(10);

        if ([NSThread isMainThread])
            [[NSRunLoop mainRunLoop] runMode:NSDefaultRunLoopMode beforeDate:[NSDate date]];

        NSRunningApplication* app = [NSWorkspace sharedWorkspace].frontmostApplication;
        if (!app)
            return active.load();

        NSString* id = app.bundleIdentifier;
        if (!id)
            return active.load();

        active = std::string(id.UTF8String) == "com.roblox.RobloxPlayer";
        return active.load();
    }
}

}
