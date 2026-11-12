#include "dm.hpp"

namespace workspace {

static Gravity gravity(uptr workspace) {
    std::vector<Gravity> found;
    float wanted = 165.231f;

    for (uptr off = 0; off < 0x1000; off += 8) {
        auto world = memory::read<uptr>(workspace + off);
        if (!memory::valid(world))
            continue;

        for (auto value : dump::matches(world, &wanted, sizeof(wanted), 0x300, 4))
            found.push_back({off, value});
    }

    if (found.empty())
        dump::couldntFind();

    std::vector<Gravity> repeated;
    for (auto value : found) {
        auto object = memory::read<uptr>(workspace + value.world);
        for (auto other : found) {
            if (value.world != other.world && value.value == other.value && object == memory::read<uptr>(workspace + other.world)) {
                repeated.push_back(value);
                break;
            }
        }
    }
    if (!repeated.empty())
        found = std::move(repeated);

    auto result = found.front();
    auto object = memory::read<uptr>(workspace + result.world);

    for (auto value : found) {
        if (memory::read<uptr>(workspace + value.world) != object || value.value != result.value)
            dump::couldntFind();
        if (value.world < result.world)
            result = value;
    }

    return result;
}

void scan() {
    auto workspace = services::WorkspaceService();
    auto result = gravity(workspace);

    dump::add("Workspace::ReadOnlyGravity", dump::number(workspace, 165.231f));
    dump::add("Workspace::World", result.world);
    dump::add("World::Gravity", result.value);
}

}
