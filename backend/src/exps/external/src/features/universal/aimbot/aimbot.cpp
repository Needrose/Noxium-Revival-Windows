#include "dm.hpp"
#include <cmath>
#include <limits>
#include <cstdint>
#include <stdlib.h>

uint32_t arc4random_uniform(uint32_t upper);

namespace aimbot {

float distance(const visual::Vec3& a, const visual::Vec3& b) {
    float x = a.x - b.x;
    float y = a.y - b.y;
    float z = a.z - b.z;
    return x * x + y * y + z * z;
}

float rank(float screenDistance, float playerDistance, const visual::State& state) {
    const auto& closest = config::current().aimbot.closestTo;
    if (closest == "Player")
        return playerDistance;
    if (closest != "Hybrid")
        return screenDistance;

    float screenScale = state.width * state.width + state.height * state.height;
    float screen = screenDistance / fmaxf(screenScale, 1.0f);
    float player = playerDistance / (playerDistance + 10000.0f);
    return (screen + player) * 0.5f;
}

static bool pickPart(uptr character, uptr humanoid, const std::string& name, bool locked, const visual::State& state, const visual::Vec2& center, const visual::Vec3& origin, const visual::Vec3& player, bool wall, float limit, float& best, visual::Vec3& point) {
    auto type = name == "Head" ? rig::Type::Unknown : rig::type(humanoid);
    auto wanted = rig::part(name, type);
    if (!*wanted)
        return false;

    auto inst = instance::findFirstChild(character, wanted);
    auto part = memory::read<uptr>(inst + Offsets::BasePart::Primitive);
    visual::Vec3 pos{};
    if (!memory::valid(part) || !memory::read(part + Offsets::Primitive::Position, &pos, sizeof(pos)))
        return false;

    visual::Vec2 screen{};
    if (!visual::project(state, pos, screen))
        return false;
    if (screen.x < 0 || screen.x > state.width)
        return false;
    if (screen.y < 0 || screen.y > state.height)
        return false;

    if (locked) {
        if (wall && !wallcheck::visible(origin, pos))
            return false;
        point = pos;
        return true;
    }

    float x = screen.x - center.x;
    float y = screen.y - center.y;
    float screenDistance = x * x + y * y;
    float value = rank(screenDistance, distance(player, pos), state);
    if (!std::isfinite(value) || screenDistance >= limit || value >= best)
        return false;

    if (wall && !wallcheck::visible(origin, pos))
        return false;

    best = value;
    point = pos;
    return true;
}

bool pick(uptr& target, const visual::State& state, const visual::Vec2& center, visual::Vec3& point, bool forceWall) {
    static thread_local std::string part;
    if (!target) {
        part = config::current().aimbot.part;
        if (part == "Random") {
            static const char* parts[] = {"Head", "Torso", "ArmL", "ArmR", "LegL", "LegR"};
            part = parts[arc4random_uniform(6)];
        }
    }

    auto localplayer = localplayer::get();
    if (!memory::valid(localplayer.player) || !memory::valid(localplayer.cam))
        return false;

    bool wall = forceWall || config::current().aimbot.wallcheck;
    bool byPlayer = config::current().aimbot.closestTo == "Player";
    bool hybrid = config::current().aimbot.closestTo == "Hybrid";
    visual::Vec3 origin{};
    if (wall && !memory::read(localplayer.cam + Offsets::Camera::CFrame + 9 * sizeof(float), &origin, sizeof(origin)))
        return false;

    visual::Vec3 position{};
    if ((byPlayer || hybrid) &&
        (!memory::valid(localplayer.primitive) ||
        !memory::read(localplayer.primitive + Offsets::Primitive::Position, &position, sizeof(position))))
        return false;

    visual::Vec2 cursor = center;
    if (!byPlayer && !input::position(state, cursor))
        return false;

    bool locked = target && config::current().aimbot.lockOn && input::button(config::current().aimbot.trigger);

    const auto& fov = config::current().fovcircle;
    float limit = fov.enabled ? fov.radius * fov.radius : std::numeric_limits<float>::infinity();
    float best = std::numeric_limits<float>::infinity();
    uptr picked = 0;
    uptr character = 0;

    for (auto player : gov::players()) {
        if (player == localplayer.player)
            continue;

        if (locked && player != target)
            continue;
        if (checks::skip(player, localplayer.player, config::current().whitelist.aimbot, config::current().aimbot.friendcheck))
            continue;

        auto model = gov::character(player);
        if (config::current().aimbot.teamcheck && checks::sameTeam(player, localplayer.player))
            continue;
        auto humanoid = config::current().aimbot.alivecheck || part != "Head" ? gov::humanoid(model) : 0;
        if (config::current().aimbot.alivecheck && !checks::alive(humanoid))
            continue;

        if (!pickPart(model, humanoid, part, locked, state, cursor, origin, position,
                wall, limit, best, point))
            continue;

        picked = player;
        character = model;
        if (locked)
            break;
    }

    if (config::current().aimbot.humanoids && (!locked || !picked)) {
        for (const auto& model : humanoids::models()) {
            if (model.inst == localplayer.character || (locked && model.inst != target))
                continue;
            if (config::current().aimbot.alivecheck && !checks::alive(model.humanoid))
                continue;

            if (!pickPart(model.inst, model.humanoid, part, locked, state, cursor, origin,
                    position, wall, limit, best, point))
                continue;

            picked = model.inst;
            character = model.inst;
            if (locked)
                break;
        }
    }

    if (locked && (!picked || (picked != character && gov::character(picked) != character)))
        return false;

    target = picked;
    if (!target || (target != character && gov::character(target) != character)) {
        target = 0;
        return false;
    }

    return true;
}

}
