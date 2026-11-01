#include "dm.hpp"

namespace humanoid {

int run(bool) {
    auto localplayer = localplayer::get();
    if (config::settings.walkspeed)
        walkspeed::set(localplayer.humanoid, config::settings.walkspeedSpeed);
    if (config::settings.jumppower)
        jumppower::set(localplayer.humanoid, config::settings.jumppowerValue);
    if (config::settings.jumpheight)
        jumpheight::set(localplayer.humanoid, config::settings.jumpheightValue);
    if (config::settings.usejumppower)
        usejumppower::set(localplayer.humanoid, config::settings.usejumppowerValue);
    return 0;
}

}
