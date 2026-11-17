#include "dm.hpp"
#include <stdlib.h>

namespace aimbot {

static bool pickPart(uptr character, uptr humanoid, const std::string& name, bool locked, const visual::State& state, const visual::Vec2& center, float& best, visual::Vec3& point) {
    auto type = name == "Head" ? rig::Type::Unknown : rig::type(humanoid);
    auto wanted = rig::part(name, type);
    if (!*wanted)
        return false;

    auto inst = instance::findFirstChild(character, wanted);
    auto part = memory::read<uptr>(inst + Offsets::BasePart::Primitive);
    visual::Vec3 pos{};
    if (!memory::valid(part) || !memory::read(part + Offsets::Primitive::Position, &pos, sizeof(pos)))
        return false;

    if (locked) {
        point = pos;
        return true;
    }

    visual::Vec2 screen{};
    if (!visual::project(state, pos, screen))
        return false;
    if (screen.x < 0 || screen.x > state.width)
        return false;
    if (screen.y < 0 || screen.y > state.height)
        return false;

    float x = screen.x - center.x;
    float y = screen.y - center.y;
    float distance = x * x + y * y;
    if (distance >= best)
        return false;

    best = distance;
    point = pos;
    return true;
}

bool pick(uptr& target, const visual::State& state, const visual::Vec2& center, visual::Vec3& point) {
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

    float best = config::current().fovcircle.radius * config::current().fovcircle.radius;
    uptr picked = 0;
    uptr character = 0;

    for (auto player : gov::players()) {
        if (player == localplayer.player)
            continue;

        if (target && player != target)
            continue;

        auto model = gov::character(player);
        if (config::current().aimbot.teamcheck && checks::sameTeam(player, localplayer.player))
            continue;
        auto humanoid = config::current().aimbot.alivecheck || part != "Head" ? gov::humanoid(model) : 0;
        if (config::current().aimbot.alivecheck && !checks::alive(humanoid))
            continue;

        if (!pickPart(model, humanoid, part, target != 0, state, center, best, point))
            continue;

        picked = player;
        character = model;
        if (target)
            break;
    }

    if (config::current().aimbot.humanoids && (!target || !picked)) {
        for (const auto& model : humanoids::models()) {
            if (model.inst == localplayer.character || (target && model.inst != target))
                continue;
            if (config::current().aimbot.alivecheck && !checks::alive(model.humanoid))
                continue;

            if (!pickPart(model.inst, model.humanoid, part, target != 0, state, center, best, point))
                continue;

            picked = model.inst;
            character = model.inst;
            if (target)
                break;
        }
    }

    target = picked;
    if (!target || (target != character && gov::character(target) != character)) {
        target = 0;
        return false;
    }

    return true;
}

}
