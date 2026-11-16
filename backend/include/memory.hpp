#pragma once

#include "offsets.hpp"
#include <mach/mach.h>
#include <string>
#include <cstdint>
#include <cstddef>

namespace memory {

using uptr = uintptr_t;

struct Target {
    task_t task = MACH_PORT_NULL;
    pid_t pid = 0;
    uptr image = 0;
    cpu_type_t arch = 0;
};

void use(Target* target);
bool isX86();
bool valid(uptr addr);
bool read(uptr addr, void* out, size_t size);
bool read(task_t target, uptr addr, void* out, size_t size);
bool write(uptr addr, const void* in, size_t size);
std::string readString(uptr addr, size_t limit = 256);
void setTask(task_t t);
task_t machTask();
pid_t machPid();

bool attach();
bool inspect(pid_t pid, task_t& target, uptr& image, cpu_type_t& arch);
uptr base();
uptr allocate(size_t size);
bool deallocate(uptr addr, size_t size);

template <typename T>
T read(uptr addr) {
    T v{};
    memory::read(addr, &v, sizeof(T));
    return v;
}

template <typename T>
bool write(uptr addr, T v) {
    return memory::write(addr, &v, sizeof(T));
}

}
