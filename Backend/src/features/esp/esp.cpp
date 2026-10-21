#include <cmath>
#include <algorithm>
#include <limits>
#include "dm.hpp"

// ofc this is wip and more shit will be added on in the future but for now, this is just a simple esp feature that draws boxes around players and shows their health and name with a skidded placeholder gui
// -falrux

namespace esp {

namespace stabilization {

bool box(uintptr_t player, uintptr_t character, uintptr_t humanoid,
    rig::Type rigType, const visual::State& state, Rect& out);
void clear();

}

Settings settings;

bool partBox(const basepart::Data& part, const visual::State& state, Rect& out) {
    float left = std::numeric_limits<float>::max();
    float top = left;
    float right = -left;
    float bottom = -left;

    for (int i = 0; i < 8; i++) {
        visual::Vec3 p{
            part.size.x * ((i & 1) ? 0.5f : -0.5f),
            part.size.y * ((i & 2) ? 0.5f : -0.5f),
            part.size.z * ((i & 4) ? 0.5f : -0.5f)
        };
        auto at = basepart::world(part, p);
        visual::Vec2 point{};
        if (!visual::project(state, at, point))
            return false;

        left = std::min(left, point.x);
        top = std::min(top, point.y);
        right = std::max(right, point.x);
        bottom = std::max(bottom, point.y);
    }

    out = {left, top, right - left, bottom - top};
    return true;
}

static bool instanceBox(uptr part, const visual::State& state, Rect& out) {
    basepart::Data data{};
    if (!basepart::read(part, data))
        return false;

    return partBox(data, state, out);
}

// this is the normal moving box for reference
static bool animatedBox(uintptr_t character, rig::Type rigType, const visual::State& state, Rect& out) {
    float left = std::numeric_limits<float>::max();
    float top = left;
    float right = -left;
    float bottom = -left;
    int parts = 0;

    for (auto part : instance::children(character)) {
        if (!rig::bodyPart(instance::name(part), rigType))
            continue;

        Rect box;
        if (!instanceBox(part, state, box))
            return false;
        left = std::min(left, box.x);
        top = std::min(top, box.y);
        right = std::max(right, box.x + box.width);
        bottom = std::max(bottom, box.y + box.height);
        parts++;
    }

    if (!parts)
        return false;

    out = {left, top, right - left, bottom - top};
    return true;
}

static Frame playerFrame(uintptr_t player, const visual::State& state) {
    Frame out;
    auto character = gov::character(player);
    auto humanoid = gov::humanoid(character);
    if (!memory::valid(player))
        return out;
    if (!memory::valid(character))
        return out;
    if (!memory::valid(humanoid))
        return out;

    auto rigType = rig::type(humanoid);
    if (rigType == rig::Type::Unknown)
        return out;

    out.name = instance::name(player);
    out.width = state.width;
    out.height = state.height;

    bool gotBox = false;
    if (settings.stabilizer)
        gotBox = stabilization::box(player, character, humanoid, rigType, state, out.box);
    // this uses the normal box until the stablized one is ready
    if (!gotBox)
        gotBox = animatedBox(character, rigType, state, out.box);
    if (!gotBox)
        return out;
    if (out.box.width <= 0 || out.box.height <= 0)
        return out;
    if (out.box.x + out.box.width < 0 || out.box.y + out.box.height < 0)
        return out;
    if (out.box.x > out.width || out.box.y > out.height)
        return out;
    if (out.box.width > out.width * 2 || out.box.height > out.height * 2)
        return out;

    if (!memory::read(humanoid + Offsets::Humanoid::Health, &out.health, sizeof(out.health)))
        return out;
    if (!memory::read(humanoid + Offsets::Humanoid::MaxHealth, &out.maxHealth, sizeof(out.maxHealth)))
        return out;

    float healthValues[] = {
        out.health,
        out.maxHealth
    };
    for (float value : healthValues) {
        if (!std::isfinite(value) || value <= 0)
            return out;
    }
    if (gov::character(player) != character)
        return out;

    out.visible = true;
    return out;
}

std::vector<Frame> frames(uptr base) {
    std::vector<Frame> out;

    if (!settings.stabilizer)
        stabilization::clear();

    visual::State state{};
    if (!visual::state(base, state))
        return out;

    for (auto player : gov::players()) {
        auto frame = playerFrame(player, state);
        if (frame.visible)
            out.push_back(std::move(frame));
    }

    return out;
}

}