#include "dm.hpp"

namespace aimbot {

bool mouseMode(uptr base, uptr& target) {
    visual::State state{};
    if (!visual::state(base, state))
        return false;

    visual::Vec2 center{};
    if (!input::position(state, center))
        return false;

    visual::Vec3 point{};
    if (!pick(target, state, center, point))
        return false;

    visual::Vec2 screen{};
    return visual::project(state, point, screen) && input::move(state, screen);
}

}
