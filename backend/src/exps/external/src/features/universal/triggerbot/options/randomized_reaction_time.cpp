#include "dm.hpp"
#include <cstdint>
#include <stdlib.h>
#include <algorithm>

uint32_t arc4random_uniform(uint32_t upper);

namespace triggerbot {

int reactionTime() {
    const auto& settings = config::current().triggerbot;

    if (!settings.randomizedReactionTime.enabled)
        return 0;

    auto min = std::max(settings.randomizedReactionTime.min, 0);
    auto max = std::max(settings.randomizedReactionTime.max, min);
    return min + arc4random_uniform(static_cast<uint32_t>(max - min) + 1);
}

}
