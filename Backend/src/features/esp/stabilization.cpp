#include <cmath>
#include <algorithm>
#include <limits>
#include <unordered_map>
#include "dm.hpp"

// i'm tryna prevent the fuckass jittering issue by smoothing shit and it's barely even working
// also, stablilzation will be toggleable later on but enabled by default
// -falrux

namespace esp::stabilization {

struct Pose {
    uintptr_t character = 0;
    uintptr_t humanoid = 0;
    uintptr_t hrp = 0;
    std::vector<basepart::Data> parts;
    visual::Vec3 hrpPos;
    int idleTicks = 0;
    bool gotHrpPos = false;
    bool ready = false;
};

static std::unordered_map<uintptr_t, Pose> poses;

// world point to hrp space
static visual::Vec3 localPoint(const basepart::Data& hrp, const visual::Vec3& point) {
    visual::Vec3 offset{
        point.x - hrp.pos.x,
        point.y - hrp.pos.y,
        point.z - hrp.pos.z
    };

    visual::Vec3 out{};
    out.x = hrp.rotation[0] * offset.x;
    out.x += hrp.rotation[3] * offset.y;
    out.x += hrp.rotation[6] * offset.z;
    out.y = hrp.rotation[1] * offset.x;
    out.y += hrp.rotation[4] * offset.y;
    out.y += hrp.rotation[7] * offset.z;
    out.z = hrp.rotation[2] * offset.x;
    out.z += hrp.rotation[5] * offset.y;
    out.z += hrp.rotation[8] * offset.z;
    return out;
}

static void localRotation(const basepart::Data& hrp, const basepart::Data& part, float* out) {
    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 3; col++) {
            out[row * 3 + col] = 0;
            for (int i = 0; i < 3; i++)
                out[row * 3 + col] += hrp.rotation[i * 3 + row] * part.rotation[i * 3 + col];
        }
    }
}

static void worldRotation(const basepart::Data& hrp, const basepart::Data& part, float* out) {
    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 3; col++) {
            out[row * 3 + col] = 0;
            for (int i = 0; i < 3; i++)
                out[row * 3 + col] += hrp.rotation[row * 3 + i] * part.rotation[i * 3 + col];
        }
    }
}

// this checks if the hrp stopped moving
// i COULD check the humanoid state and i might do that later on if I decide to
static bool idle(uintptr_t hrp) {
    auto primitive = memory::read<uintptr_t>(hrp + Offsets::BasePart::Primitive);
    if (!memory::valid(primitive))
        return false;

    visual::Vec3 velocity{};
    if (!memory::read(primitive + Offsets::Primitive::AssemblyLinearVelocity, &velocity, sizeof(velocity)))
        return false;

    float speed = velocity.x * velocity.x + velocity.y * velocity.y + velocity.z * velocity.z;
    float limit = std::max(settings.idleSpeed, 0.0f);
    return std::isfinite(speed) && speed <= limit * limit;
}

// this is to save the idle body
static bool capture(uintptr_t character, uintptr_t humanoid, uintptr_t hrpInst,
    rig::Type type, const basepart::Data& hrp, Pose& out) {
    Pose pose;

    for (auto part : instance::children(character)) {
        if (!rig::bodyPart(instance::name(part), type))
            continue;

        basepart::Data data{};
        if (!basepart::read(part, data))
            return false;

        basepart::Data saved{};
        saved.pos = localPoint(hrp, data.pos);
        saved.size = data.size;
        localRotation(hrp, data, saved.rotation);
        pose.parts.push_back(saved);
    }

    size_t expected = type == rig::Type::R6 ? 6 : 15;
    if (pose.parts.size() != expected)
        return false;

    pose.character = character;
    pose.humanoid = humanoid;
    pose.hrp = hrpInst;
    pose.hrpPos = hrp.pos;
    pose.gotHrpPos = true;
    pose.ready = true;
    out = std::move(pose);
    return true;
}

static void smoothenHrp(Pose& pose, basepart::Data& hrp) {
    if (!pose.gotHrpPos) {
        pose.hrpPos = hrp.pos;
        pose.gotHrpPos = true;
        return;
    }

    visual::Vec3 change{
        hrp.pos.x - pose.hrpPos.x,
        hrp.pos.y - pose.hrpPos.y,
        hrp.pos.z - pose.hrpPos.z
    };
    float distance = change.x * change.x + change.y * change.y + change.z * change.z;
    float snap = std::max(settings.snapDistance, 0.0f);
    if (!std::isfinite(distance) || distance > snap * snap) {
        pose.hrpPos = hrp.pos;
        return;
    }

    float smoothing = std::clamp(settings.smoothing, 0.0f, 0.95f);
    float follow = 1.0f - smoothing;
    pose.hrpPos.x += change.x * follow;
    pose.hrpPos.y += change.y * follow;
    pose.hrpPos.z += change.z * follow;
    hrp.pos = pose.hrpPos;
}

// this moves the saved body with the hrp
static bool project(const Pose& pose, const basepart::Data& hrp,
    const visual::State& state, Rect& out) {
    float left = std::numeric_limits<float>::max();
    float top = left;
    float right = -left;
    float bottom = -left;

    for (const auto& saved : pose.parts) {
        basepart::Data part{};
        part.pos = basepart::world(hrp, saved.pos);
        part.size = saved.size;
        worldRotation(hrp, saved, part.rotation);

        Rect box;
        if (!partBox(part, state, box))
            return false;
        left = std::min(left, box.x);
        top = std::min(top, box.y);
        right = std::max(right, box.x + box.width);
        bottom = std::max(bottom, box.y + box.height);
    }

    out = {left, top, right - left, bottom - top};
    return true;
}

bool box(uintptr_t player, uintptr_t character, uintptr_t humanoid,
    rig::Type type, const visual::State& state, Rect& out) {
    auto hrpInst = instance::findFirstChild(character, "HumanoidRootPart");
    if (!memory::valid(hrpInst))
        return false;

    basepart::Data hrp{};
    if (!basepart::read(hrpInst, hrp))
        return false;

    auto& pose = poses[player];
    bool changed = pose.character != character;
    changed = changed || pose.humanoid != humanoid;
    changed = changed || pose.hrp != hrpInst;
    if (changed) {
        // new character or respawn
        pose = {};
        pose.character = character;
        pose.humanoid = humanoid;
        pose.hrp = hrpInst;
    }

    if (!pose.ready) {
        if (idle(hrpInst))
            pose.idleTicks++;
        else
            pose.idleTicks = 0;

        if (pose.idleTicks >= std::max(settings.idleFrames, 1))
            capture(character, humanoid, hrpInst, type, hrp, pose);
    }
    if (!pose.ready)
        return false;

    smoothenHrp(pose, hrp);
    return project(pose, hrp, state, out);
}

void clear() {
    poses.clear();
}

}
