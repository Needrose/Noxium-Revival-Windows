#include "dm.hpp"
#include <limits>

// for now, this aimbot just forces your camera to look at the targetted players head and it doesn't use your mouse (this will be an option later in the future ofc)

namespace aimbot {

bool update(uptr base, uptr& target) {
    auto localplayer = localplayer::get();
    if (!memory::valid(localplayer.player) || !memory::valid(localplayer.cam))
        return false;

    visual::State state{};
    if (!target && !visual::state(base, state))
        return false;

    float best = std::numeric_limits<float>::infinity();
    visual::Vec3 point{};
    uptr picked = 0;
    uptr model = 0;

    for (auto player : gov::players()) {
        if (player == localplayer.player || (target && player != target))
            continue;

        auto character = gov::character(player);
        if (config::settings.aimbotAlivecheck && !checks::alive(gov::humanoid(character)))
            continue;
        if (config::settings.aimbotTeamcheck && checks::sameTeam(player, localplayer.player))
            continue;

        auto head = instance::findFirstChild(character, "Head");
        basepart::Data part{};
        if (!basepart::read(head, part))
            continue;

        if (target) {
            point = part.pos;
            picked = player;
            model = character;
            break;
        }

        visual::Vec2 screen{};
        if (!visual::project(state, part.pos, screen))
            continue;
        if (screen.x < 0 || screen.x > state.width)
            continue;
        if (screen.y < 0 || screen.y > state.height)
            continue;

        float x = screen.x - state.width * 0.5f;
        float y = screen.y - state.height * 0.5f;
        float distance = x * x + y * y;
        if (distance >= best)
            continue;

        best = distance;
        point = part.pos;
        picked = player;
        model = character;
    }

    target = picked;
    if (!target || gov::character(target) != model) {
        target = 0;
        return false;
    }
    return camera::aim(localplayer.cam, point);
}

}
