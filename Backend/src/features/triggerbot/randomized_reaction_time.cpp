#include "dm.hpp"
#include <stdlib.h>
#include <algorithm>

namespace triggerbot {

int reactionTime() {
    if (!config::settings.triggerbotRandomizedReactionTime)
        return 0;
    auto min = std::max(config::settings.triggerbotReactionMin, 0);
    auto max = std::max(config::settings.triggerbotReactionMax, min);
    return min + arc4random_uniform(static_cast<uint32_t>(max - min) + 1);
}

}
