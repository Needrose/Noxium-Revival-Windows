#include "dm.hpp"

namespace triggerbot {

uintptr_t target(uintptr_t base) {
    auto local = localplayer::get();
    if (!memory::valid(local.player) || !memory::valid(local.cam))
        return false;

    visual::Vec3 origin{};
    if (!memory::read(local.cam + Offsets::Camera::CFrame + 9 * sizeof(float), &origin, sizeof(origin)))
        return false;

    visual::State state{};
    if (!visual::state(base, state))
        return false;

    float x = state.width * 0.5f;
    float y = state.height * 0.5f;

    for (auto player : gov::players()) {
        if (player == local.player)
            continue;

        auto character = gov::character(player);
        auto humanoid = gov::humanoid(character);
        if (config::settings.triggerbotAlivecheck && !checks::alive(humanoid))
            continue;
        if (config::settings.triggerbotTeamcheck && checks::sameTeam(player, local.player))
            continue;

        auto type = rig::type(humanoid);
        if (type == rig::Type::Unknown)
            continue;

        for (auto part : instance::children(character)) {
            if (!rig::bodyPart(instance::name(part), type))
                continue;

            basepart::Data data{};
            esp::Rect box{};
            if (!basepart::read(part, data) || !esp::partBox(data, state, box))
                continue;
            if (x >= box.x && x <= box.x + box.width && y >= box.y && y <= box.y + box.height &&
                wallcheck::visible(origin, data.pos))
                return player;
        }
    }

    return false;
}

}
