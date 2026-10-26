#import <Cocoa/Cocoa.h>
#include "dm.hpp"

namespace aimbot {

int run(bool) {
    auto base = memory::base();
    if (!base)
        return 1;

    uptr target = 0;

    while (true) {
        @autoreleasepool {
            bool held = input::button(config::settings.aimbotTrigger);

            // if the trigger keybind is being held down, then we will continue to aim at the targetted players head until released
            if (input::focused() && held)
                update(base, target);
            else
                target = 0;
        }
    }
}

}
