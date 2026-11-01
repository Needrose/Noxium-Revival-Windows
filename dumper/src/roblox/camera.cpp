#include "dm.hpp"
#include <array>
#include <cmath>

namespace camera {

static uptr current() {
    auto workspace = services::WorkspaceService();
    std::vector<uptr> found;

    for (auto inst : instance::children(workspace)) {
        if (instance::className(inst) == "Camera")
            found.push_back(inst);
    }

    return dump::one(found);
}

static uptr viewport(uptr cam) {
    std::vector<uptr> found;

    for (uptr off = 0; off < 0x400; off += 4) {
        float inset = memory::read<float>(cam + off);
        if (!std::isfinite(inset) || inset < 20 || inset > 100)
            continue;

        float content = visualengine::height() - inset;
        for (auto at : dump::matches(cam, &content, sizeof(content), 0x400)) {
            if (at >= 8)
                found.push_back(at - 8);
        }
    }

    return dump::one(found);
}

void scan() {
    auto cam = current();
    std::array<float, 2> size = {visualengine::width(), visualengine::height()};

    dump::add("Camera::CFrame", dump::property("CFrame"));
    dump::add("Camera::CameraSubject", dump::property("CameraSubject"));
    dump::add("Camera::CameraType", dump::property("CameraType"));
    dump::add("Camera::FieldOfView", dump::property("FieldOfView"));
    dump::add("Camera::ViewportSize", dump::one(dump::matches(cam, size.data(), sizeof(size), 0x400)));
    dump::add("Camera::Viewport", viewport(cam));
}

}
