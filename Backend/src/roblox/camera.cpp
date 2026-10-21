#include "dm.hpp"
#include <cmath>

namespace camera {

static bool unit(visual::Vec3& v) {
    float len = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    if (!std::isfinite(len) || len < 0.0001f)
        return false;

    v.x /= len;
    v.y /= len;
    v.z /= len;
    return true;
}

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
    if (!unit(back))
        return false;

    visual::Vec3 right{back.z, 0, -back.x};
    if (!unit(right))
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
