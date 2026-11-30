#include "dm.hpp"

namespace fov {

void run() {
    auto camera = localplayer::camera();
    if (!memory::valid(camera))
        return;

    api::store().set("fov", camera, Offsets::Camera::FieldOfView);
}

}
