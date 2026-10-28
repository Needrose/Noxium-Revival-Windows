#include "dm.hpp"
#include <cstring>
#include <algorithm>

namespace arch {

void raycast() {
    struct Raycast {
        uptr desc;
        uptr offset;
        uptr function;
    };
    std::vector<Raycast> found;
    auto base = memory::base();
    memory::cache(true);

    for (const auto& seg : memory::segments) {
        if (seg.name.rfind("__DATA", 0) != 0)
            continue;

        for (size_t at = 0; at < seg.size; at += 0x10000) {
            std::vector<uint8_t> bytes(std::min<size_t>(0x10000, seg.size - at));
            if (!memory::read(seg.start + at, bytes.data(), bytes.size()))
                continue;

            for (size_t i = 0; i + 16 <= bytes.size(); i += 8) {
                uptr table;
                uptr name;
                std::memcpy(&table, bytes.data() + i, sizeof(table));
                std::memcpy(&name, bytes.data() + i + 8, sizeof(name));
                if (!memory::inImage(table) || !memory::valid(name))
                    continue;

                auto desc = seg.start + at + i;
                auto type = rtti::name(desc);
                if (type.find("RBX::Reflection::BoundFuncDesc<RBX::WorldRoot,") != 0)
                    continue;
                if (memory::rawString(name) != "Raycast")
                    continue;

                for (uptr off = 0x40; off < 0xb0; off += 8) {
                    auto function = memory::read<uptr>(desc + off);
                    if (function % 4)
                        continue;
                    for (const auto& text : memory::segments) {
                        if (text.name == "__TEXT" && function >= text.start && function - text.start < text.size)
                            found.push_back({desc - base, off, function - base});
                    }
                }
            }
        }
    }

    memory::cache(false);
    if (found.size() != 1)
        dump::couldntFind();

    dump::add("WorldRoot::RaycastBoundDesc", found[0].desc);
    dump::add("WorldRoot::RaycastBoundFn", found[0].offset);
    dump::add("WorldRoot::RaycastFn", found[0].function);
}

}
