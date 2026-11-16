#import <Cocoa/Cocoa.h>
#include "dm.hpp"
#include <chrono>
#include <thread>

namespace aimbot {

int run(bool) {
    uptr target = 0;

    while (true) {
        @autoreleasepool {
            if (!api::ready() || !features::on(features::Name::Aimbot)) {
                target = 0;
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
                continue;
            }

            bool held = input::button(config::current().aimbot.trigger);

            // if the trigger keybind is being held down, then we will keep aiming at the target's selected bodypart until the trigger is released
            if (input::focused() && held) {
                if (!update(memory::base(), target))
                    std::this_thread::sleep_for(std::chrono::milliseconds(5));
            } else {
                target = 0;
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
        }
    }
}

}
