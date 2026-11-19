#include "dm.hpp"
#import <Cocoa/Cocoa.h>
#import <ApplicationServices/ApplicationServices.h>
#include <array>
#include <atomic>
#include <chrono>
#include <mutex>
#include <thread>
#include <cmath>

extern "C" bool rbxWindow(pid_t pid, NSRect* out, CGWindowID* id);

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

// https://eastmanreference.com/complete-list-of-applescript-key-codes
bool tap(int code) {
    auto pid = memory::machPid();
    if (pid <= 0)
        return false;

    auto down = CGEventCreateKeyboardEvent(nullptr, static_cast<CGKeyCode>(code), true);
    auto up = CGEventCreateKeyboardEvent(nullptr, static_cast<CGKeyCode>(code), false);
    if (!down || !up) {
        if (down) CFRelease(down);
        if (up) CFRelease(up);
        return false;
    }

    CGEventSetFlags(down, 0);
    CGEventSetFlags(up, 0);
    CGEventPostToPid(pid, down);
    std::this_thread::sleep_for(std::chrono::milliseconds(40));
    CGEventPostToPid(pid, up);
    CFRelease(down);
    CFRelease(up);
    return true;
}

bool button(int code) {
    return CGEventSourceButtonState(kCGEventSourceStateHIDSystemState, static_cast<CGMouseButton>(code));
}

bool position(const visual::State& state, visual::Vec2& point) {
    NSRect bounds;
    if (state.width <= 0 || state.height <= 0 || !rbxWindow(memory::machPid(), &bounds, nullptr))
        return false;

    NSPoint mouse = [NSEvent mouseLocation];
    float scale = state.width / bounds.size.width;
    point.x = (mouse.x - bounds.origin.x) * scale;
    point.y = state.height - (mouse.y - bounds.origin.y) * scale;

    return point.x >= 0 && point.x <= state.width && point.y >= 0 && point.y <= state.height;
}

bool move(const visual::State& state, const visual::Vec2& point) {
    if (!std::isfinite(point.x) || !std::isfinite(point.y))
        return false;
    if (point.x < 0 || point.x > state.width || point.y < 0 || point.y > state.height)
        return false;

    NSRect bounds;
    if (state.width <= 0 || state.height <= 0 || !rbxWindow(memory::machPid(), &bounds, nullptr))
        return false;

    float scale = bounds.size.width / state.width;
    CGPoint mouse = CGPointMake(bounds.origin.x + point.x * scale,
        NSMaxY([NSScreen screens].firstObject.frame) - bounds.origin.y - (state.height - point.y) * scale);

    return focused() && CGWarpMouseCursorPosition(mouse) == kCGErrorSuccess;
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

static bool front() {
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

void update() {
    auto* client = api::current();
    if (!client)
        return;

    bool menu = false;
    bool textbox = false;
    client->input = front() && localplayer::menuIsOpened(menu) && !menu &&
        localplayer::textboxIsFocused(textbox) && !textbox;
}

bool focused() {
    auto* client = api::current();
    return client ? client->input.load(std::memory_order_relaxed) : front();
}

}
