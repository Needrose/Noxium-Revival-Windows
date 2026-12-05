#pragma once

#include "offsets.hpp"
#include <windows.h>
#include <string>
#include <cstdint>
#include <cstddef>
#include <vector>

namespace memory {

using uptr = uintptr_t;

struct Target {
    HANDLE process = nullptr;
    DWORD pid = 0;
    uptr image = 0;
};

void use(Target* target);
bool isX86();
bool valid(uptr addr);
bool read(uptr addr, void* out, size_t size);
bool read(HANDLE target, uptr addr, void* out, size_t size);
bool write(uptr addr, const void* in, size_t size);
std::string readString(uptr addr, size_t limit = 256);
void setProcess(HANDLE proc);
HANDLE processHandle();
DWORD processId();

bool attach();
bool inspect(DWORD pid, HANDLE& target, uptr& image);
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

template <typename T>
bool writeSpam(uptr addr, const T& value, int iterations) {
    if (iterations <= 0 || !memory::valid(addr))
        return false;

    for (int i = 0; i < iterations; ++i) {
        if (!memory::write(addr, &value, sizeof(T)))
            return false;
    }

    return true;
}

}
