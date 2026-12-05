#include "dm.hpp"
#include <chrono>
#include <memory>
#include <algorithm>
#include <thread>
#include <cmath>
#include <unordered_set>
#include <unordered_map>
#include <mutex>

namespace wallcheck {

static void save(Scene scene, uint64_t epoch) {
    auto* client = api::current();
    std::lock_guard hold(client->wall);
    if (client->epoch == epoch)
        client->walls = std::move(scene);
}

static bool readPart(uintptr_t inst, basepart::Data& part) {
    auto primitive = memory::read<uintptr_t>(inst + Offsets::BasePart::Primitive);
    if (!memory::valid(primitive))
        return false;

    uint8_t flags = 0;
    float transparency = 0;
    if (!memory::read(primitive + Offsets::Primitive::Flags, &flags, sizeof(flags)) ||
        !(flags & Offsets::PrimitiveFlags::CanQuery))
        return false;
    if (!memory::read(inst + Offsets::BasePart::ReadableTransparency, &transparency, sizeof(transparency)) ||
        !std::isfinite(transparency) || transparency >= 1)
        return false;
    if (!basepart::read(inst, part, 10000))
        return false;

    for (float value : {part.pos.x, part.pos.y, part.pos.z}) {
        if (!std::isfinite(value))
            return false;
    }
    for (float value : part.rotation) {
        if (!std::isfinite(value))
            return false;
    }
    return true;
}

static std::shared_ptr<const std::vector<basepart::Data>> gather() {
    auto workspace = services::WorkspaceService();
    if (!memory::valid(workspace))
        return {};

    auto out = std::make_shared<std::vector<basepart::Data>>();
    std::vector<uintptr_t> pending{workspace};
    std::unordered_set<uintptr_t> characters;
    std::unordered_set<uintptr_t> seen;
    for (auto player : gov::players())
        characters.insert(gov::character(player));
    if (config::current().triggerbot.humanoids || config::current().aimbot.humanoids) {
        for (const auto& model : humanoids::models())
            characters.insert(model.inst);
    }

    while (!pending.empty()) {
        auto inst = pending.back();
        pending.pop_back();
        if (!memory::valid(inst) || characters.count(inst) || !seen.insert(inst).second)
            continue;

        if (basepart::isaBasePart(instance::className(inst))) {
            basepart::Data part{};
            if (readPart(inst, part))
                out->push_back(part);
        }

        auto children = instance::children(inst);
        pending.insert(pending.end(), children.begin(), children.end());
    }
    return out;
}

static bool hit(const basepart::Data& part, const visual::Vec3& origin, const visual::Vec3& direction, float distance, float& at) {
    auto pos = basepart::local(part, origin);
    auto ray = basepart::localVector(part, direction);
    float p[] = {pos.x, pos.y, pos.z};
    float d[] = {ray.x, ray.y, ray.z};
    float half[] = {part.size.x * 0.5f, part.size.y * 0.5f, part.size.z * 0.5f};
    float low = 0;
    float high = distance;

    for (int i = 0; i < 3; i++) {
        if (std::abs(d[i]) < 0.00001f) {
            if (p[i] < -half[i] || p[i] > half[i])
                return false;
            continue;
        }

        float first = (-half[i] - p[i]) / d[i];
        float second = (half[i] - p[i]) / d[i];
        if (first > second)
            std::swap(first, second);
        low = std::max(low, first);
        high = std::min(high, second);
        if (low > high)
            return false;
    }

    if (!(low > 0.05f && low < distance))
        return false;

    at = low;
    return true;
}

Scene parts() {
    auto* client = api::current();
    if (!client)
        return {};
    {
        std::lock_guard hold(client->wall);
        if (client->walls)
            return client->walls;
    }

    auto scene = gather();
    if (scene)
        save(scene, client->epoch.load());
    return scene;
}

bool raycast(const visual::Vec3& origin, const visual::Vec3& direction, float distance, visual::Vec3& point) {
    auto scene = parts();
    if (!scene)
        return false;

    float best = distance;
    bool found = false;

    for (const auto& part : *scene) {
        float at = 0;
        if (hit(part, origin, direction, best, at)) {
            best = at;
            found = true;
        }
    }

    if (!found)
        return false;

    point = {
        origin.x + direction.x * best,
        origin.y + direction.y * best,
        origin.z + direction.z * best
    };
    return true;
}

bool visible(const visual::Vec3& origin, const visual::Vec3& target) {
    Scene parts;
    {
        auto* client = api::current();
        std::lock_guard hold(client->wall);
        parts = client->walls;
    }
    if (!parts)
        return false;

    visual::Vec3 direction{target.x - origin.x, target.y - origin.y, target.z - origin.z};
    float distance = std::sqrt(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
    if (!std::isfinite(distance) || distance < 0.0001f)
        return false;
    direction.x /= distance;
    direction.y /= distance;
    direction.z /= distance;

    for (const auto& part : *parts) {
        float at = 0;
        if (hit(part, origin, direction, distance, at))
            return false;
    }
    return true;
}

int run(bool) {
    while (true) {
        bool ready = api::ready();
        const auto& aim = config::current().aimbot;
        bool checking = features::on(features::Name::Aimbot) && (aim.wallcheck || aimbot::silent());
        if (!ready || (!features::on(features::Name::Triggerbot) && !checking && !config::current().clicktp.enabled)) {
            save({}, api::current()->epoch);
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
            continue;
        }

        auto epoch = api::current()->epoch.load();
        save(gather(), epoch);
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
}

}
