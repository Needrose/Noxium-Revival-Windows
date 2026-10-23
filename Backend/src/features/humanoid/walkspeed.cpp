#include "dm.hpp"

namespace walkspeed {

float get(uptr inst) {
    return memory::read<float>(inst + Offsets::Humanoid::Walkspeed);
}

bool set(uptr inst, float speed) {
    if (!memory::valid(inst))
        return false;

    memory::write(inst + Offsets::Humanoid::Walkspeed, speed);
    return memory::write(inst + Offsets::Humanoid::WalkspeedCheck, speed);
}

}