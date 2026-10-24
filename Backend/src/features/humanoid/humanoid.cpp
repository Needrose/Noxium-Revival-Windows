#include "dm.hpp"

namespace humanoid {

int run(bool) {
    auto localplayer = localplayer::get();
    walkspeed::set(localplayer.humanoid, config::settings.walkspeedSpeed);
    return 0;
}

}
