#pragma once

#include <cstddef>
#include <cstdint>

#include "../src/update/offsets.hpp"

namespace Offsets {
    // offsets that need to be renamed
    namespace Camera {
        inline constexpr uintptr_t CFrame = Rotation;
    }
    namespace Primitive {
        inline constexpr uintptr_t CFrame = Rotation;
    }
    namespace BasePart {
        inline constexpr uintptr_t ReadableTransparency = Transparency;
    }
    // offsets that are missing
    namespace FriendService {
        inline constexpr uintptr_t Entries = 0;
        inline constexpr uintptr_t Count = 0;
    }
}
