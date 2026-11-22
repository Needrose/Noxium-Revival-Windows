#include "dm.hpp"
#include <algorithm>
#include <cstring>
#include <set>

namespace arm64 {

static bool address(uptr at, unsigned reg, uptr& out) {
    auto op = memory::read<uint32_t>(at);
    auto next = memory::read<uint32_t>(at + 4);
    if ((op & 0x9f00001f) != (0x90000000 | reg) ||
        (next & 0xffc003ff) != (0x91000000 | (reg << 5) | reg))
        return false;

    int64_t imm = ((op >> 29) & 3) | (((op >> 5) & 0x7ffff) << 2);
    if (imm & (1 << 20))
        imm -= 1 << 21;
    out = static_cast<uptr>(static_cast<intptr_t>(at & ~uptr(0xfff)) + imm * 0x1000) + ((next >> 10) & 0xfff);
    return true;
}

std::optional<uptr> loaded(uptr base) {
    const std::string wanted = "IsLoaded";
    std::vector<uptr> names;

    for (const auto& seg : memory::segments) {
        if (seg.name != "__TEXT")
            continue;

        for (size_t at = 0; at < seg.size; at += 0x10000) {
            auto size = std::min<size_t>(0x10000 + wanted.size(), seg.size - at);
            std::vector<char> data(size);
            if (!memory::read(seg.start + at, data.data(), data.size()))
                continue;
            for (size_t i = 0; i < 0x10000 && i + wanted.size() < data.size(); ++i) {
                if (!std::memcmp(data.data() + i, wanted.data(), wanted.size()) && !data[i + wanted.size()])
                    names.push_back(seg.start + at + i);
            }
        }
    }

    std::set<uptr> found;
    for (const auto& seg : memory::segments) {
        if (seg.name != "__TEXT")
            continue;

        for (size_t at = 0; at < seg.size; at += 0x10000) {
            auto size = std::min<size_t>(0x10000 + 8, seg.size - at);
            std::vector<uint32_t> data(size / sizeof(uint32_t));
            if (!memory::read(seg.start + at, data.data(), data.size() * sizeof(uint32_t)))
                continue;
            for (size_t i = 0; i + 1 < data.size() && i * 4 < 0x10000; ++i) {
                if ((data[i] & 0x9f00001f) != 0x90000003)
                    continue;
                auto ref = seg.start + at + i * 4;
                if (ref < seg.start + 8)
                    continue;
                uptr name = 0, getter = 0;
                if (!address(ref, 3, name) || std::find(names.begin(), names.end(), name) == names.end() ||
                    !address(ref - 8, 1, getter) || !memory::inImage(getter))
                    continue;
                auto op = memory::read<uint32_t>(getter);
                auto off = (op >> 10) & 0xfff;
                if ((op & 0xffc003ff) == 0x39400000 && memory::read<uint32_t>(getter + 4) == 0xd65f03c0 &&
                    off && memory::read<uint8_t>(base + off) == 1)
                    found.insert(off);
            }
        }
    }

    if (found.size() != 1)
        return {};
    return *found.begin();
}

}
