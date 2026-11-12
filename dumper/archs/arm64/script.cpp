#include "dm.hpp"
#include <cstring>
#include <vector>

namespace arm64 {

static bool adrp(uint32_t op, uptr pc, unsigned reg, uptr& out) {
    if ((op & 0x9f00001f) != (0x90000000 | reg))
        return false;

    int64_t imm = ((op >> 29) & 3) | (((op >> 5) & 0x7ffff) << 2);
    if (imm & (1 << 20))
        imm -= 1 << 21;

    auto page = static_cast<intptr_t>(pc & ~uptr(0xfff));
    out = static_cast<uptr>(page + imm * 0x1000);
    return true;
}

static bool add(uint32_t op, unsigned dst, unsigned src, uptr page, uptr& out) {
    if ((op & 0xffc00000) != 0x91000000)
        return false;
    if (((op >> 5) & 0x1f) != src || (op & 0x1f) != dst)
        return false;
    out = page + ((op >> 10) & 0xfff);
    return true;
}

static uptr bl(uint32_t op, uptr pc) {
    if ((op & 0xfc000000) != 0x94000000)
        return 0;
    int64_t imm = op & 0x3ffffff;
    if (imm & (1 << 25))
        imm -= 1 << 26;
    return pc + imm * 4;
}

static uptr b(uint32_t op, uptr pc) {
    if ((op & 0xfc000000) != 0x14000000)
        return 0;
    int64_t imm = op & 0x3ffffff;
    if (imm & (1 << 25))
        imm -= 1 << 26;
    return pc + imm * 4;
}

static uint32_t insn(uptr at) {
    return memory::read<uint32_t>(at);
}

static std::vector<uptr> strings(const char* wanted) {
    std::vector<uptr> out;
    auto size = std::strlen(wanted) + 1;

    for (const auto& seg : memory::segments) {
        if (seg.name != "__TEXT")
            continue;
        for (size_t at = 0; at < seg.size; at += 0x10000) {
            std::vector<uint8_t> bytes(std::min<size_t>(0x10000 + size, seg.size - at));
            if (!memory::read(seg.start + at, bytes.data(), bytes.size()))
                continue;
            for (size_t i = 0; i < 0x10000 && i + size <= bytes.size(); i++) {
                if (!std::memcmp(bytes.data() + i, wanted, size))
                    out.push_back(seg.start + at + i);
            }
        }
    }
    return out;
}

static std::vector<uptr> xrefs(uptr text) {
    std::vector<uptr> out;

    for (const auto& seg : memory::segments) {
        if (seg.name != "__TEXT")
            continue;
        for (size_t at = 0; at < seg.size; at += 0x10000) {
            std::vector<uint8_t> bytes(std::min<size_t>(0x10000 + 8, seg.size - at));
            if (!memory::read(seg.start + at, bytes.data(), bytes.size()))
                continue;
            for (size_t i = 0; i + 8 <= bytes.size() && i < 0x10000; i += 4) {
                uint32_t ins[2];
                std::memcpy(ins, bytes.data() + i, sizeof(ins));
                auto pc = seg.start + at + i;
                for (unsigned reg = 0; reg < 32; reg++) {
                    uptr page = 0;
                    if (!adrp(ins[0], pc, reg, page))
                        continue;
                    for (unsigned dst = 0; dst < 32; dst++) {
                        uptr value = 0;
                        if (add(ins[1], dst, reg, page, value) && value == text)
                            out.push_back(pc);
                    }
                }
            }
        }
    }
    return out;
}

static uptr ldrbImm(uptr at) {
    auto op = insn(at);
    if ((op & 0xffc003e0) != 0x39400000)
        return 0;
    if (insn(at + 4) != 0xd65f03c0)
        return 0;
    return (op >> 10) & 0xfff;
}

static uptr addImmX0(uptr at, size_t size) {
    std::vector<uptr> found;
    for (size_t i = 0; i + 4 <= size; i += 4) {
        auto op = insn(at + i);
        if ((op & 0xffc003ff) != 0x91000000)
            continue;
        found.push_back((op >> 10) & 0xfff);
    }
    return dump::one(found);
}

static uptr stub(uptr at) {
    auto facet = bl(insn(at + 8), at + 8);
    auto loader = b(insn(at + 16), at + 16);
    if (!facet || !loader)
        return 0;
    if (insn(at) != 0xa9bf7bfd)
        return 0;

    auto field = ldrbImm(loader);
    if (!field)
        return 0;
    return addImmX0(facet, 0x40) + field;
}

uptr requireBypass() {
    auto text = dump::one(strings("Cannot require a RobloxScript module from a non RobloxScript context"));
    auto refs = xrefs(text);
    if (refs.empty())
        dump::couldntFind();

    std::vector<uptr> found;
    for (auto ref : refs) {
        auto start = ref > 0x900 ? ref - 0x900 : ref;
        for (uptr at = start; at + 4 <= ref; at += 4) {
            auto target = bl(insn(at), at);
            if (!target || !memory::inImage(target))
                continue;
            auto off = stub(target);
            if (off)
                found.push_back(off);
        }
    }
    return dump::one(found);
}

}
