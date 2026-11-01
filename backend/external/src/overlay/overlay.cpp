#include "dm.hpp"

extern "C" int start(uintptr_t base, pid_t pid);

extern "C" bool showOverlay() {
    return features::on(features::Name::Esp) || config::settings.fovCircle;
}

namespace overlay {

int run(bool) {
    auto base = memory::base();
    pid_t pid = 0;
    pid_for_task(memory::machTask(), &pid);

    return start(base, pid);
}

}
