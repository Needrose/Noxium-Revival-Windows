#include "dm.hpp"
#include <cmath>

// credits to @doggowarrior14252672 on Discord for the POC and suggestion <3

namespace fly {

static thread_local Saved saved;

static constexpr int writes = 150;
static constexpr float defaultGravity = 196.2f;

void reset() {
    auto* client = api::current();
    if (saved.primitive && saved.epoch == client->epoch && gov::game(memory::base()) == client->game) {
        bool ok = true;
        auto player = localplayer::get();
        if (player.primitive == saved.primitive) {
            ok &= memory::write(saved.primitive + Offsets::Primitive::AssemblyLinearVelocity, visual::Vec3{});
            ok &= memory::write(saved.primitive + Offsets::Primitive::AssemblyAngularVelocity, visual::Vec3{});
        }

        if (!ok)
            return;
    }

    auto workspace = services::WorkspaceService();
    uptr world = 0;
    if (memory::valid(workspace) &&
        memory::read(workspace + Offsets::Workspace::World, &world, sizeof(world)) &&
        saved.world && world == saved.world)
        memory::write(world + Offsets::World::Gravity, saved.gravity);

    saved = {};
    client->flying = false;
}

static bool save(const localplayer::Data& player) {
    Saved data;
    data.humanoid = player.humanoid;
    data.primitive = player.primitive;

    auto workspace = services::WorkspaceService();
    data.world = memory::read<uptr>(workspace + Offsets::Workspace::World);
    data.epoch = api::current()->epoch;

    float gravity = 0;
    if (memory::read(workspace + Offsets::Workspace::ReadOnlyGravity, &gravity, sizeof(gravity)) &&
        std::isfinite(gravity) && gravity > 0.01f)
        data.gravity = gravity;
    else if (memory::read(data.world + Offsets::World::Gravity, &gravity, sizeof(gravity)) &&
        std::isfinite(gravity) && gravity > 0.01f)
        data.gravity = gravity;

    if (!memory::valid(data.world) ||
        data.epoch != api::current()->epoch ||
        gov::game(memory::base()) != api::current()->game)
        return false;

    saved = data;
    api::current()->flying = true;
    return true;
}

bool update() {
    const auto& settings = config::current().fly;
    float speed = settings.speed;
    if (!std::isfinite(speed) || speed < 0)
        return false;

    auto localplayer = localplayer::get();
    if (!memory::valid(localplayer.humanoid) ||
        !memory::valid(localplayer.primitive) ||
        !memory::valid(localplayer.cam))
        return false;

    auto epoch = api::current()->epoch.load();
    if (saved.primitive != localplayer.primitive || saved.humanoid != localplayer.humanoid || saved.epoch != epoch) {
        reset();
        if (api::current()->flying)
            return false;
        if (!save(localplayer))
            return false;
    }

    bool ok = memory::writeSpam(saved.world + Offsets::World::Gravity, 0.0f, 25);

    float frame[12];
    if (!memory::read(localplayer.cam + Offsets::Camera::CFrame, frame, sizeof(frame)))
        return false;

    for (float value : frame) {
        if (!std::isfinite(value))
            return false;
    }

    bool focused = input::focused();
    float x = static_cast<float>(focused && input::key(settings.right)) -
        static_cast<float>(focused && input::key(settings.left));
    float y = static_cast<float>(focused && input::key(settings.up)) -
        static_cast<float>(focused && input::key(settings.down));
    float z = static_cast<float>(focused && input::key(settings.forward)) -
        static_cast<float>(focused && input::key(settings.back));

    visual::Vec3 velocity{
        frame[0] * x - frame[2] * z,
        frame[3] * x + y - frame[5] * z,
        frame[6] * x - frame[8] * z
    };

    if (!std::isfinite(velocity.x) || !std::isfinite(velocity.y) || !std::isfinite(velocity.z))
        return false;

    if (visual::unit(velocity)) {
        velocity.x *= speed;
        velocity.y *= speed;
        velocity.z *= speed;
    }

    ok &= memory::writeSpam(localplayer.primitive + Offsets::Primitive::AssemblyLinearVelocity, velocity, writes);

    return ok;
}

}
