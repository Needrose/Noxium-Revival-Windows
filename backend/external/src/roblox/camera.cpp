#include "dm.hpp"

namespace camera {

// camera aiming
bool aim(uptr cam, const visual::Vec3& point) {
    if (!memory::valid(cam))
        return false;

    float frame[12];
    if (!memory::read(cam + Offsets::Camera::CFrame, frame, sizeof(frame)))
        return false;
    for (float value : frame) {
        if (!std::isfinite(value))
            return false;
    }

    visual::Vec3 back{frame[9] - point.x, frame[10] - point.y, frame[11] - point.z};
    if (!visual::unit(back))
        return false;

    visual::Vec3 right{back.z, 0, -back.x};
    if (!visual::unit(right))
        return false;

    visual::Vec3 up{
        back.y * right.z - back.z * right.y,
        back.z * right.x - back.x * right.z,
        back.x * right.y - back.y * right.x
    };

    float rotation[] = {
        right.x, up.x, back.x,
        right.y, up.y, back.y,
        right.z, up.z, back.z
    };
    return memory::write(cam + Offsets::Camera::CFrame, rotation, sizeof(rotation));
}

}

// i'll write camera aimming later