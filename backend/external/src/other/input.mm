#import <Cocoa/Cocoa.h>
#import <ApplicationServices/ApplicationServices.h>
#include "dm.hpp"
#include <array>
#include <atomic>
#include <chrono>
#include <mutex>
#include <thread>

namespace input {

static std::array<std::atomic<pid_t>, 128> presses{};
static std::atomic_bool active = false;
static std::atomic<pid_t> frontPid = 0;
static std::mutex focusLock;
static auto check = std::chrono::steady_clock::time_point{};

static CGEventRef keyEvent(CGEventTapProxy, CGEventType type, CGEventRef event, void*) {
    if (type != kCGEventKeyDown)
        return event;
    if (CGEventGetIntegerValueField(event, kCGKeyboardEventAutorepeat))
        return event;

    auto code = static_cast<size_t>(CGEventGetIntegerValueField(event, kCGKeyboardEventKeycode));
    if (code < presses.size()) {
        @autoreleasepool {
            presses[code] = [NSWorkspace sharedWorkspace].frontmostApplication.processIdentifier;
        }
    }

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
    static std::once_flag once;
    std::call_once(once, [] { std::thread(listen).detach(); });
}

bool key(int code) {
    return CGEventSourceKeyState(kCGEventSourceStateHIDSystemState, static_cast<CGKeyCode>(code));
}

bool button(int code) {
    return CGEventSourceButtonState(kCGEventSourceStateHIDSystemState, static_cast<CGMouseButton>(code));
}

bool pressed(int code) {
    if (code < 0 || code >= 128)
        return false;

    auto* client = api::current();
    return client && client->keys[code].exchange(false);
}

pid_t take(int code) {
    start();
    return presses[code].exchange(0);
}

bool focused() {
    @autoreleasepool {
        std::lock_guard<std::mutex> hold(focusLock);
        auto now = std::chrono::steady_clock::now();
        if (now < check)
            return active.load() && (!api::current() || frontPid.load() == memory::machPid());

        check = now + std::chrono::milliseconds(10);

        NSRunningApplication* app = [NSWorkspace sharedWorkspace].frontmostApplication;
        if (!app)
            return false;

        NSString* id = app.bundleIdentifier;
        if (!id)
            return false;

        frontPid = app.processIdentifier;
        active = std::string(id.UTF8String) == "com.roblox.RobloxPlayer";
        return active.load() && (!api::current() || frontPid.load() == memory::machPid());
    }
}

}
