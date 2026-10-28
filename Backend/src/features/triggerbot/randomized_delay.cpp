#include "dm.hpp"
#include <stdlib.h>
#include <algorithm>

namespace triggerbot {

int delay() {
    auto ms = std::max(config::settings.triggerbotDelay, 25);
    if (config::settings.triggerbotRandomizedDelay)
        ms += arc4random_uniform(98) + 1;
    return ms;
}

}
