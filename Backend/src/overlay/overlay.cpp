#include "dm.hpp"

extern "C" int start(uintptr_t base, pid_t pid);

namespace overlay {

int run() {
    memory::attach();

    auto base = memory::base();
    pid_t pid = 0;
    pid_for_task(memory::machTask(), &pid);

    return start(base, pid);
}

}