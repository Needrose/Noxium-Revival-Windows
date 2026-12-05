#include "dm.hpp"
#include <chrono>
#include <cmath>
#include <thread>

namespace infjump {

static float velocity(const localplayer::Data& local) {
    if (usejumppower::get(local.humanoid))
        return jumppower::get(local.humanoid);

    auto height = jumpheight::get(local.humanoid);
    return std::sqrt(2 * gravity::get() * height);
}

static constexpr int writes = 10000;

static bool jump(const localplayer::Data& local, float speed) {
    auto velocity = memory::read<visual::Vec3>(local.primitive + Offsets::Primitive::AssemblyLinearVelocity);
    if (velocity.y < speed)
        velocity.y = speed;

    return memory::writeSpam(local.primitive + Offsets::Primitive::AssemblyLinearVelocity,
        velocity, writes);
}

int run(bool) {
    localplayer::Data local{};
    uint64_t epoch = 0;

    while (true) {
        if (epoch != api::current()->epoch) {
            local = {};
            epoch = api::current()->epoch;
        }
        if (!api::ready() || !features::on(features::Name::Infjump)) {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            continue;
        }

        if (!input::focused()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            continue;
        }

        if (input::pressed(VK_SPACE)) { // space
            local = localplayer::get();
            if (!memory::valid(local.humanoid) || !memory::valid(local.primitive))
                continue;

            jump(local, velocity(local));
        }
    }
}

}
