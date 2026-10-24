#include "dm.hpp"
#include <array>
#include <cmath>

namespace camera {

static bool near(float a, float b, float tolerance = 0.002f) {
    return std::isfinite(a) && std::abs(a - b) <= tolerance;
}

static uptr current() {
    auto workspace = services::WorkspaceService();
    std::vector<uptr> found;

    for (auto inst : instance::children(workspace)) {
        if (instance::className(inst) == "Camera")
            found.push_back(inst);
    }

    return dump::one(found);
}

static uptr cframe(uptr cam) {
    float wanted[] = {
        1, 0, 0,
        0, 0.965926f, 0.258819f,
        0, -0.258819f, 0.965926f
    };
    std::vector<uptr> found;

    for (uptr off = 0; off + 48 < 0x400; off += 4) {
        std::array<float, 12> value;
        if (!memory::read(cam + off, value.data(), sizeof(value)))
            continue;

        bool same = true;
        for (int i = 0; i < 9; i++)
            same &= near(value[i], wanted[i]);
        if (same)
            found.push_back(off);
    }

    if (found.empty())
        dump::couldntFind();
    return found.front();
}

static uptr fov(uptr cam) {
    std::vector<uptr> found;

    for (uptr off = 0; off < 0x400; off += 4) {
        if (near(memory::read<float>(cam + off), 1.3166f))
            found.push_back(off);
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

    dump::add("Camera::CFrame", cframe(cam));
    dump::add("Camera::CameraSubject", dump::property("CameraSubject"));
    dump::add("Camera::CameraType", dump::property("CameraType"));
    dump::add("Camera::FieldOfView", fov(cam));
    dump::add("Camera::ViewportSize", dump::one(dump::matches(cam, size.data(), sizeof(size), 0x400)));
    dump::add("Camera::Viewport", viewport(cam));
}

}
