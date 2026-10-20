// i'm sorry about the bullshit comments i made in this code I jst wanted to make a ref to smth ok
// -falrux

#include <cmath>
#include "dm.hpp"

namespace basepart {

// part reading yay :pear: :pear: yay pears!! :pear: :pear: :pear: :pear: :pear: #skidded #ilovezeriterats
bool read(uptr part, Data& out) {
    auto primitive = memory::read<uptr>(part + Offsets::BasePart::Primitive);
    if (!memory::valid(primitive))
        return false;

    if (!memory::read(primitive + Offsets::Primitive::Position, &out.pos, sizeof(out.pos)))
        return false;
    if (!memory::read(primitive + Offsets::Primitive::Size, &out.size, sizeof(out.size)))
        return false;
    if (!memory::read(primitive + Offsets::Primitive::Rotation, out.rotation, sizeof(out.rotation)))
        return false;

    float sizes[] = {
        out.size.x,
        out.size.y,
        out.size.z
    };
    for (float value : sizes) {
        if (!std::isfinite(value) || value <= 0 || value > 100)
            return false;
    }

    return true;
}

// local point to world yay :lemon: :lemon: :lemon: :lemon: yay lemonss!! :lemon: :lemon: #skidded 
visual::Vec3 world(const Data& part, const visual::Vec3& point) {
    visual::Vec3 out = part.pos;
    out.x += part.rotation[0] * point.x;
    out.x += part.rotation[1] * point.y;
    out.x += part.rotation[2] * point.z;
    out.y += part.rotation[3] * point.x;
    out.y += part.rotation[4] * point.y;
    out.y += part.rotation[5] * point.z;
    out.z += part.rotation[6] * point.x;
    out.z += part.rotation[7] * point.y;
    out.z += part.rotation[8] * point.z;
    return out;
}

}
