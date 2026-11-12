#include "dm.hpp"
#include <algorithm>
#include <cstring>

namespace arm64 {

void log() {
    const char message[] = "CGAssociateMouseAndMouseCursorPosition() failed, error code is %i"; // yes i'm using a error message to find the func addr
    std::vector<uptr> strings;
    std::vector<uptr> found;
    auto base = memory::base();

    for (const auto& seg : memory::segments) {
        if (seg.name != "__TEXT")
            continue;

        for (size_t at = 0; at < seg.size; at += 0x10000) {
            std::vector<uint8_t> bytes(std::min<size_t>(0x10000 + sizeof(message), seg.size - at));
            if (!memory::read(seg.start + at, bytes.data(), bytes.size()))
                continue;

            for (size_t i = 0; i < 0x10000 && i + sizeof(message) <= bytes.size(); i++) {
                if (!std::memcmp(bytes.data() + i, message, sizeof(message)))
                    strings.push_back(seg.start + at + i);
            }
        }
    }

    auto text = dump::one(strings);
    for (const auto& seg : memory::segments) {
        if (seg.name != "__TEXT")
            continue;

        for (size_t at = 0; at < seg.size; at += 0x10000) {
            std::vector<uint8_t> bytes(std::min<size_t>(0x10000 + 12, seg.size - at));
            if (!memory::read(seg.start + at, bytes.data(), bytes.size()))
                continue;

            for (size_t i = 0; i < 0x10000 && i + 16 <= bytes.size(); i += 4) {
                uint32_t ins[4];
                std::memcpy(ins, bytes.data() + i, sizeof(ins));
                if ((ins[0] & 0x9f00001f) != 0x90000001 || (ins[1] & 0xffc003ff) != 0x91000021 || ins[2] != 0x52800060 || (ins[3] & 0xfc000000) != 0x94000000)
                    continue;

                int64_t pages = ((ins[0] >> 29) & 3) | (((ins[0] >> 5) & 0x7ffff) << 2);
                if (pages & (1 << 20))
                    pages -= 1 << 21;

                auto pc = seg.start + at + i;
                auto address = (pc & ~uptr(0xfff)) + pages * 4096 + ((ins[1] >> 10) & 0xfff);
                if (address != text)
                    continue;

                int64_t offset = ins[3] & 0x3ffffff;
                if (offset & (1 << 25))
                    offset -= 1 << 26;

                auto function = pc + 12 + offset * 4;
                if (function >= seg.start && function - seg.start < seg.size)
                    found.push_back(function - base);
            }
        }
    }

    dump::add("LogService::Print", dump::one(found));
}

}
