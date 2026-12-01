#include "dm.hpp"

extern "C" int start(void* rbx);

extern "C" void updateFrames(uintptr_t base) {
    auto& frames = api::current()->frames;
    bool menu = false;
    if (localplayer::menuIsOpened(menu) && !menu && features::on(features::Name::Esp))
        frames.frames = esp::frames(base);
    else
        frames.frames.clear();

    if (!frames.frames.empty()) {
        frames.width = frames.frames[0].width;
        frames.height = frames.frames[0].height;
        return;
    }

    visual::State state{};
    if (config::current().fovcircle.enabled)
        visual::state(base, state);
    frames.width = state.width;
    frames.height = state.height;
}

extern "C" float frameWidth(void) {
    return api::current()->frames.width;
}

extern "C" float frameHeight(void) {
    return api::current()->frames.height;
}

extern "C" bool useRbx(void* rbx) {
    api::bind(static_cast<api::Client*>(rbx));
    return api::ready();
}

extern "C" pid_t rbxPid() { return memory::machPid(); }
extern "C" uintptr_t rbxBase() { return memory::base(); }

extern "C" bool showOverlay() {
    bool menu = false;
    return (localplayer::menuIsOpened(menu) && !menu && features::on(features::Name::Esp)) ||
        config::current().fovcircle.enabled;
}

namespace overlay {

int run(bool) {
    return start(api::current());
}

}
