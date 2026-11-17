#include "dm.hpp"

extern "C" int start(void* rbx);

extern "C" bool useRbx(void* rbx) {
    api::bind(static_cast<api::Client*>(rbx));
    return api::ready();
}

extern "C" pid_t rbxPid() { return memory::machPid(); }
extern "C" uintptr_t rbxBase() { return memory::base(); }

extern "C" bool showOverlay() {
    return features::on(features::Name::Esp) || config::current().fovcircle.enabled;
}

namespace overlay {

int run(bool) {
    return start(api::current());
}

}
