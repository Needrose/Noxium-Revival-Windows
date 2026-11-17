#include "dm.hpp"

namespace fly {

void reset() {
    auto localplayer = localplayer::get();

    if (memory::valid(localplayer.primitive))
        memory::write(localplayer.primitive + Offsets::Primitive::AssemblyLinearVelocity, visual::Vec3{});
}

bool update(float x, float y, float z) {
    auto localplayer = localplayer::get();
    if (!memory::valid(localplayer.primitive) || !memory::valid(localplayer.cam))
        return false;

    float frame[12];
    if (!memory::read(localplayer.cam + Offsets::Camera::CFrame, frame, sizeof(frame)))
        return false;

    visual::Vec3 right{frame[0], 0, frame[6]};
    visual::Vec3 forward{-frame[2], 0, -frame[8]};

    visual::Vec3 velocity{
        right.x * x + forward.x * z,
        right.y * x + forward.y * z + y,
        right.z * x + forward.z * z
    };

    if (visual::unit(velocity)) {
        velocity.x *= config::current().fly.speed;
        velocity.y *= config::current().fly.speed;
        velocity.z *= config::current().fly.speed;
    }

    // this stops velocity from slowly floating down which pmtfo
    velocity.y += config::current().fly.hover;
    return memory::write(localplayer.primitive + Offsets::Primitive::AssemblyLinearVelocity, velocity);
}

}
