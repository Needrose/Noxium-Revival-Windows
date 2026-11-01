#include "dm.hpp"
#include <stdlib.h>
#include <algorithm>

namespace triggerbot {

int delay() {
    auto ms = std::max(config::settings.triggerbotDelay, 25);
    if (config::settings.triggerbotRandomizedDelay) {
        auto min = std::max(config::settings.triggerbotDelayMin, 0);
        auto max = std::max(config::settings.triggerbotDelayMax, min);
        ms += min + arc4random_uniform(static_cast<uint32_t>(max - min) + 1);
    }
    return ms;
}

}
