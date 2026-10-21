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

void scan() {
    auto cam = current();

    std::vector<uptr> frames;
    for (uptr off = 0; off + 48 < 0x400; off += 4) {
        std::array<float, 12> v;
        if (!memory::read(cam + off, v.data(), sizeof(v)))
            continue;

        float wanted[] = {
            1, 0, 0,
            0, 0.965926f, 0.258819f,
            0, -0.258819f, 0.965926f
        };
        bool same = true;
        for (int i = 0; i < 9; ++i)
            same &= near(v[i], wanted[i]);

        if (same)
            frames.push_back(off);
    }

    if (frames.empty())
        throw std::runtime_error("couldn't find");
    dump::add("Camera::CFrame", frames.front());

    std::vector<uptr> fovs;
    for (uptr off = 0; off < 0x400; off += 4) {
        if (near(memory::read<float>(cam + off), 1.3166f))
            fovs.push_back(off);
    }
    dump::add("Camera::FieldOfView", dump::one(fovs));

    std::array<float, 2> size = {visualengine::width(), visualengine::height()};
    dump::add("Camera::ViewportSize", dump::one(dump::matches(cam, size.data(), sizeof(size), 0x400)));

    std::vector<uptr> viewports;
    for (uptr off = 0; off < 0x400; off += 4) {
        float inset = memory::read<float>(cam + off);
        if (!std::isfinite(inset) || inset < 20 || inset > 100)
            continue;

        float content = visualengine::height() - inset;
        for (auto at : dump::matches(cam, &content, sizeof(content), 0x400)) {
            if (at >= 8)
                viewports.push_back(at - 8);
        }
    }

    auto at = dump::one(viewports);
    dump::add("Camera::Viewport", at);
}

}
