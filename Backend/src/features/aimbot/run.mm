#import <Cocoa/Cocoa.h>
#import <ApplicationServices/ApplicationServices.h>
#include "dm.hpp"

namespace aimbot {

int run(bool) {
    auto base = memory::base();
    pid_t pid = 0;
    if (!base || pid_for_task(memory::machTask(), &pid) != KERN_SUCCESS)
        return 1;

    uptr target = 0;

    while (true) {
        @autoreleasepool {
            [[NSRunLoop currentRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:0.008]];
            auto app = [NSWorkspace sharedWorkspace].frontmostApplication;
            auto button = static_cast<CGMouseButton>(config::settings.aimbotTrigger);
            bool held = CGEventSourceButtonState(kCGEventSourceStateCombinedSessionState, button);

            // if the trigger keybind is being held down, then we will continue to aim at the targetted players head until released
            if (app.processIdentifier == pid && held)
                update(base, target);
            else
                target = 0;
        }
    }
}

}
