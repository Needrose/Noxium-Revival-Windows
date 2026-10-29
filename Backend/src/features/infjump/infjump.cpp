#include "dm.hpp"
#include <chrono>
#include <cmath>
#include <thread>

namespace infjump {

static float jumpSpeed(const localplayer::Data& local) {
    if (memory::read<bool>(local.humanoid + Offsets::Humanoid::UseJumpPower))
        return memory::read<float>(local.humanoid + Offsets::Humanoid::JumpPower);

    auto height = memory::read<float>(local.humanoid + Offsets::Humanoid::JumpHeight);
    return std::sqrt(2 * gravity::get() * height);
}

static bool jump(const localplayer::Data& local, float speed) {
    auto velocity = memory::read<visual::Vec3>(local.primitive + Offsets::Primitive::AssemblyLinearVelocity);
    if (velocity.y < speed)
        velocity.y = speed;

    return memory::write(local.primitive + Offsets::Primitive::AssemblyLinearVelocity, velocity);
}

int run(bool) {
    localplayer::Data local{};
    auto end = std::chrono::steady_clock::time_point{};
    float speed = 0;

    while (true) {
        if (!features::on(features::Name::Infjump)) {
            input::pressed(49);
            end = {};
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            continue;
        }

        bool focused = input::focused();
        auto now = std::chrono::steady_clock::now();

        if (input::pressed(49)) { // space
            if (!focused)
                continue;

            local = localplayer::get();
            if (!memory::valid(local.humanoid) || !memory::valid(local.primitive))
                continue;

            speed = jumpSpeed(local);
            end = std::chrono::steady_clock::now() + std::chrono::milliseconds(34);
        }

        if (now < end)
            jump(local, speed);
    }
}

}
