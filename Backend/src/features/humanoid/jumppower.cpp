#include "dm.hpp"

namespace jumppower {

float get(uintptr_t inst) {
    return memory::read<float>(inst + Offsets::Humanoid::JumpPower);
}

bool set(uintptr_t inst, float value) {
    if (!memory::valid(inst))
        return false;

    return memory::write(inst + Offsets::Humanoid::JumpPower, value);
}

}
