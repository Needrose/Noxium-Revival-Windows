#include <cstring>
#include <algorithm>
#include "dm.hpp"
#include "overlay.h"

// this copies the cpp frames over to objc
size_t readFrames(uintptr_t base, DrawFrame* out, size_t max) {
    auto current = esp::frames(base);
    size_t count = std::min(current.size(), max);

    for (size_t i = 0; i < count; i++) {
        const auto& frame = current[i];
        std::strncpy(out[i].name, frame.name.c_str(), sizeof(out[i].name) - 1);
        out[i].name[sizeof(out[i].name) - 1] = '\0';
        out[i].x = frame.box.x;
        out[i].y = frame.box.y;
        out[i].w = frame.box.width;
        out[i].h = frame.box.height;
        out[i].hp = frame.health;
        out[i].maxHp = frame.maxHealth;
        out[i].sw = frame.width;
        out[i].sh = frame.height;
    }

    return count;
}
