#include "dm.hpp"
#include <chrono>
#include <cmath>

namespace fly {

static uptr primitive = 0;
static uptr cam = 0;
static auto nextCheck = std::chrono::steady_clock::time_point{};

static bool unit(visual::Vec3& v) {
    float len = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    if (!std::isfinite(len) || len < 0.0001f)
        return false;

    v.x /= len;
    v.y /= len;
    v.z /= len;
    return true;
}

void reset() {
    if (memory::valid(primitive))
        memory::write(primitive + Offsets::Primitive::AssemblyLinearVelocity, visual::Vec3{});

    primitive = 0;
    cam = 0;
    nextCheck = {};
}

static bool refresh() {
    auto now = std::chrono::steady_clock::now();
    if (memory::valid(primitive) && memory::valid(cam) && now < nextCheck)
        return true;

    auto character = gov::localPlayerCharacter();
    auto hrp = instance::findFirstChild(character, "HumanoidRootPart");
    primitive = memory::read<uptr>(hrp + Offsets::BasePart::Primitive);
    cam = gov::localPlayerCam();
    nextCheck = now + std::chrono::milliseconds(250);

    return memory::valid(primitive) && memory::valid(cam);
}

bool update(float x, float y, float z) {
    if (!refresh())
        return false;

    float frame[12];
    if (!memory::read(cam + Offsets::Camera::CFrame, frame, sizeof(frame)))
        return false;

    visual::Vec3 right{frame[0], frame[3], frame[6]};
    visual::Vec3 forward{-frame[2], -frame[5], -frame[8]};

    visual::Vec3 velocity{
        right.x * x + forward.x * z,
        right.y * x + forward.y * z + y,
        right.z * x + forward.z * z
    };

    if (unit(velocity)) {
        velocity.x *= config::settings.flySpeed;
        velocity.y *= config::settings.flySpeed;
        velocity.z *= config::settings.flySpeed;
    }

    return memory::write(primitive + Offsets::Primitive::AssemblyLinearVelocity, velocity);
}

}
