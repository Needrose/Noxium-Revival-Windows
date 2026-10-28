#include "dm.hpp"
#include <stdlib.h>

namespace triggerbot {

int reactionTime() {
    if (!config::settings.triggerbotRandomizedReactionTime)
        return 0;
    return 128 + arc4random_uniform(153);
}

}
