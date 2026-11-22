#include "dm.hpp"
#include <algorithm>
#include <cstring>
#include <set>

namespace arm64 {

static uptr branch(uint32_t op, uptr pc) {
    if ((op & 0xfc000000) != 0x94000000)
        return 0;

    int64_t value = op & 0x3ffffff;

    if (value & (1 << 25))
        value -= 1 << 26;

    return pc + value * 4;
}

static uptr find(const char* text, unsigned reg, bool after) {
    std::set<uptr> found;

    for (const auto& seg : memory::segments) {
        if (seg.name != "__TEXT")
            continue;

        std::vector<uint8_t> bytes(seg.size);

        if (!memory::read(seg.start, bytes.data(), bytes.size()))
            continue;

        auto size = std::strlen(text);
        auto at = std::search(bytes.begin(), bytes.end(), text, text + size + 1);

        if (at == bytes.end())
            continue;

        uptr str = seg.start + (at - bytes.begin());

        for (size_t i = 0; i + 20 <= bytes.size(); i += 4) {
            uint32_t op = 0;
            std::memcpy(&op, bytes.data() + i, sizeof(op));

            if ((op & 0x9f00001f) != (0x90000000 | reg))
                continue;

            int64_t value = ((op >> 29) & 3) | (((op >> 5) & 0x7ffff) << 2);

            if (value & (1 << 20))
                value -= 1 << 21;

            auto page = static_cast<uptr>((seg.start + i) & ~uptr(0xfff)) + value * 4096;
            bool match = false;

            for (size_t j = i + 4; j <= i + 16; j += 4) {
                uint32_t add = 0;
                std::memcpy(&add, bytes.data() + j, sizeof(add));

                if ((add & 0xffc003ff) == (0x91000000 | (reg << 5) | reg) && page + ((add >> 10) & 0xfff) == str)
                    match = true;
            }

            if (!match)
                continue;

            auto pc = seg.start + i;

            if (after) {
                for (uptr j = 8; j < 0xa0; j += 4) {
                    if (memory::read<uint32_t>(pc + j) != 0x52800022)
                        continue;

                    auto fn = branch(memory::read<uint32_t>(pc + j + 4), pc + j + 4);

                    if (memory::inImage(fn))
                        found.insert(fn - memory::base());
                }
            } else {
                for (uptr j = 4; j <= 0x20; j += 4) {
                    auto fn = branch(memory::read<uint32_t>(pc - j), pc - j);

                    if (memory::inImage(fn)) {
                        found.insert(fn - memory::base());
                        break;
                    }
                }
            }
        }
    }

    return dump::one({found.begin(), found.end()});
}

void tasks() {
    auto submit = find("[FLog::Error] [VideoDeviceInput::raiseWithDMWriteLock] Unable to raise property change due to no DataModel.", 2, true);
    auto check = find("DM Lock Violation", 0, false);
    dump::add("DataModel::SubmitTask", submit);
    dump::add("DataModel::HasWriteLock", check);
}

}
