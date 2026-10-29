#import <ApplicationServices/ApplicationServices.h>
#include "dm.hpp"
#include <chrono>
#include <thread>

namespace triggerbot {

int run(bool) {
    auto base = memory::base();
    if (!base)
        return 1;

    CGEventSourceRef source = CGEventSourceCreate(kCGEventSourceStatePrivate);
    if (!source)
        return 1;
    CGEventSourceSetLocalEventsSuppressionInterval(source, 0);

    auto next = std::chrono::steady_clock::time_point{};
    auto reaction = std::chrono::steady_clock::time_point{};
    uintptr_t seen = 0;
    CGEventRef up = nullptr;
    while (true) {
        if (!features::on(features::Name::Triggerbot)) {
            if (up) {
                CGEventPost(kCGHIDEventTap, up);
                CFRelease(up);
                up = nullptr;
            }
            seen = 0;
            next = {};
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            continue;
        }

        auto now = std::chrono::steady_clock::now();
        if (up) {
            if (now < next && input::focused()) {
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
                continue;
            }

            CGEventPost(kCGHIDEventTap, up);
            CFRelease(up);
            up = nullptr;
            next = std::chrono::steady_clock::now() + std::chrono::milliseconds(delay());
            continue;
        }

        if (!input::focused()) {
            seen = 0;
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            continue;
        }

        auto player = target(base);
        if (!player) {
            seen = 0;
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            continue;
        }
        if (player != seen) {
            seen = player;
            next = {};
            reaction = std::chrono::steady_clock::now() + std::chrono::milliseconds(reactionTime());
        }
        if (now < next) {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            continue;
        }
        if (std::chrono::steady_clock::now() < reaction) {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            continue;
        }

        CGEventRef event = CGEventCreate(nullptr);
        if (!event)
            continue;
        CGPoint position = CGEventGetLocation(event);
        CFRelease(event);

        CGEventRef down = CGEventCreateMouseEvent(source, kCGEventLeftMouseDown, position, kCGMouseButtonLeft);
        up = CGEventCreateMouseEvent(source, kCGEventLeftMouseUp, position, kCGMouseButtonLeft);
        if (down && up && input::focused()) {
            CGEventSetIntegerValueField(down, kCGMouseEventClickState, 1);
            CGEventSetIntegerValueField(up, kCGMouseEventClickState, 1);
            CGEventPost(kCGHIDEventTap, down);
            next = std::chrono::steady_clock::now() + std::chrono::milliseconds(25);
        } else {
            if (up)
                CFRelease(up);
            up = nullptr;
        }
        if (down)
            CFRelease(down);
    }
}

}
