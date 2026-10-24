#include "dm.hpp"

namespace velocityspeed {

bool set(float x, float z, float speed) {
    auto localplayer = localplayer::get();
    if (!memory::valid(localplayer.primitive) || !memory::valid(localplayer.cam))
        return false;

    float frame[12];
    visual::Vec3 velocity{};
    if (!memory::read(localplayer.cam + Offsets::Camera::CFrame, frame, sizeof(frame)))
        return false;
    if (!memory::read(localplayer.primitive + Offsets::Primitive::AssemblyLinearVelocity, &velocity, sizeof(velocity)))
        return false;

    visual::Vec3 direction{
        frame[0] * x - frame[2] * z,
        0,
        frame[6] * x - frame[8] * z
    };

    if (visual::unit(direction)) {
        velocity.x = direction.x * speed;
        velocity.z = direction.z * speed;
    } else {
        velocity.x = 0;
        velocity.z = 0;
    }

    return memory::write(localplayer.primitive + Offsets::Primitive::AssemblyLinearVelocity, velocity);
}

int run(bool) {
    pid_t pid = 0;
    if (pid_for_task(memory::machTask(), &pid) != KERN_SUCCESS)
        return 1;

    while (true) {
        bool focused = input::focused(pid);

        float x = focused && input::key(config::settings.flyRight);
        x -= focused && input::key(config::settings.flyLeft);
        float z = focused && input::key(config::settings.flyForward);
        z -= focused && input::key(config::settings.flyBackward);
        set(x, z, config::settings.velocityspeedSpeed);
    }
}

}
