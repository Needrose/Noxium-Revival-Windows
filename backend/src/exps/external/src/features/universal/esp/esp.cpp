#include <cmath>
#include <algorithm>
#include <limits>
#include "dm.hpp"

namespace esp {

namespace stabilizer {

bool box(uintptr_t inst, uintptr_t character, uintptr_t humanoid, rig::Type rigType, const visual::State& state, Rect& out);
void clean(const std::vector<uintptr_t>& instances);
void clear();

}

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

void addBox(Rect& out, const Rect& box, bool& first) {
    if (first) {
        out = box;
        first = false;
        return;
    }

    float right = std::max(out.x + out.width, box.x + box.width);
    float bottom = std::max(out.y + out.height, box.y + box.height);
    out.x = std::min(out.x, box.x);
    out.y = std::min(out.y, box.y);
    out.width = right - out.x;
    out.height = bottom - out.y;
}

static bool instanceBox(uptr part, const visual::State& state, Rect& out) {
    basepart::Data data{};
    if (!basepart::read(part, data))
        return false;

    return partBox(data, state, out);
}

// this is the normal moving box for reference
static bool animatedBox(uintptr_t character, rig::Type rigType, const visual::State& state, Rect& out) {
    bool first = true;

    for (auto part : instance::children(character)) {
        if (!rig::bodyPart(instance::name(part), rigType))
            continue;

        Rect box;
        if (!instanceBox(part, state, box))
            return false;
        addBox(out, box, first);
    }

    return !first;
}

static bool onScreen(uintptr_t character, const visual::State& state) {
    auto root = instance::findFirstChild(character, "HumanoidRootPart");
    auto primitive = memory::read<uptr>(root + Offsets::BasePart::Primitive);
    visual::Vec3 pos{};
    if (!memory::valid(primitive) || !memory::read(primitive + Offsets::Primitive::Position, &pos, sizeof(pos)))
        return true;
    if (!std::isfinite(pos.x) || !std::isfinite(pos.y) || !std::isfinite(pos.z))
        return true;

    const auto* m = state.matrix;
    float x = m[0] * pos.x + m[1] * pos.y + m[2] * pos.z + m[3];
    float y = m[4] * pos.x + m[5] * pos.y + m[6] * pos.z + m[7];
    float w = m[12] * pos.x + m[13] * pos.y + m[14] * pos.z + m[15];
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(w))
        return true;

    constexpr float radius = 32.0f;
    auto outside = [&](float value, int row, float sign) {
        float a = m[12] + sign * m[row];
        float b = m[13] + sign * m[row + 1];
        float c = m[14] + sign * m[row + 2];
        float margin = radius * std::sqrt(a * a + b * b + c * c);
        return std::isfinite(margin) && w + sign * value < -margin;
    };

    return !outside(x, 0, 1) && !outside(x, 0, -1) &&
        !outside(y, 4, 1) && !outside(y, 4, -1);
}

static Frame frame(uintptr_t inst, uintptr_t character, const visual::State& state) {
    Frame out;
    if (!memory::valid(character) || !onScreen(character, state))
        return out;

    auto humanoid = gov::humanoid(character);
    if (!memory::valid(humanoid))
        return out;

    auto rigType = rig::type(humanoid);
    if (rigType == rig::Type::Unknown)
        return out;

    out.name = instance::name(inst);
    out.width = state.width;
    out.height = state.height;

    bool gotBox = false;
    if (config::current().esp.stabilizer)
        gotBox = stabilizer::box(inst, character, humanoid, rigType, state, out.box);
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
    out.visible = true;
    return out;
}

static Frame playerFrame(uintptr_t player, const visual::State& state) {
    if (!memory::valid(player))
        return {};

    auto character = gov::character(player);
    auto out = frame(player, character, state);
    if (gov::character(player) != character)
        return {};
    if (out.visible)
        teams::color(player, out.color);
    return out;
}

static bool inRange(uptr inst, const visual::Vec3& pos, float maxDist) {
    if (maxDist <= 0)
        return true;
    if (!memory::valid(inst))
        return false;

    auto root = instance::findFirstChild(inst, "HumanoidRootPart");
    if (!memory::valid(root))
        return false;

    auto prim = memory::read<uptr>(root + Offsets::BasePart::Primitive);
    visual::Vec3 partPos{};
    if (!memory::valid(prim) || !memory::read(prim + Offsets::Primitive::Position, &partPos, sizeof(partPos)))
        return false;

    if (!std::isfinite(partPos.x) || !std::isfinite(partPos.y) || !std::isfinite(partPos.z))
        return false;

    float x = partPos.x - pos.x;
    float y = partPos.y - pos.y;
    float z = partPos.z - pos.z;
    return x * x + y * y + z * z <= maxDist * maxDist;
}

std::vector<Frame> frames(uptr base) {
    std::vector<Frame> out;
    auto players = gov::players();
    std::vector<uptr> instances;

    if (!config::current().esp.stabilizer)
        stabilizer::clear();

    visual::State state{};
    if (!visual::state(base, state))
        return out;

    auto lp = localplayer::get();
    auto local = lp.player;
    visual::Vec3 pos{};
    bool gotPos = memory::valid(lp.primitive) && memory::read(lp.primitive + Offsets::Primitive::Position, &pos, sizeof(pos)) && std::isfinite(pos.x) && std::isfinite(pos.y) && std::isfinite(pos.z);
    float maxDist = config::current().esp.distanceLimitMax;
    if (maxDist > 0 && !gotPos)
        return out;

    for (auto player : players) {
        if (checks::skip(player, local, config::current().whitelist.esp, config::current().esp.friendcheck))
            continue;

        if (player == local) {
            if (!config::current().esp.allowLocalplayer)
                continue;
        } else if (!config::current().esp.allowLocalplayerTeam && checks::sameTeam(player, local)) {
            continue;
        }
        auto inst = gov::character(player);
        if (!inRange(inst, pos, maxDist))
            continue;

        auto frame = playerFrame(player, state);
        if (frame.visible) {
            instances.push_back(player);
            out.push_back(std::move(frame));
        }
    }

    if (config::current().esp.humanoids) {
        for (const auto& model : humanoids::models()) {
            if (!inRange(model.inst, pos, maxDist))
                continue;

            auto current = frame(model.inst, model.inst, state);
            if (current.visible) {
                instances.push_back(model.inst);
                out.push_back(std::move(current));
            }
        }
    }

    if (config::current().esp.stabilizer)
        stabilizer::clean(instances);

    return out;
}

}
