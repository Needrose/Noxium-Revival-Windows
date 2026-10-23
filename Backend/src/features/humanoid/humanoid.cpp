#include "dm.hpp"

namespace humanoid {

int run(bool) {
    auto character = gov::localPlayerCharacter();
    auto hum = gov::humanoid(character);
    walkspeed::set(hum, config::settings.walkspeedSpeed);
    return 0;
}

}
