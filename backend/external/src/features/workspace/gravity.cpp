#include "dm.hpp"

namespace gravity {

float get() {
    auto workspace = services::WorkspaceService();
    auto world = memory::read<uintptr_t>(workspace + Offsets::Workspace::World);
    return memory::read<float>(world + Offsets::World::Gravity);
}

bool set(float value) {
    auto workspace = services::WorkspaceService();
    if (!memory::valid(workspace))
        return false;

    auto world = memory::read<uintptr_t>(workspace + Offsets::Workspace::World);
    if (!memory::valid(world))
        return false;

    return memory::write(world + Offsets::World::Gravity, value);
}

void run() {
    auto world = memory::read<uintptr_t>(services::WorkspaceService() + Offsets::Workspace::World);
    api::store().set("gravity", world, Offsets::World::Gravity);
}

}
