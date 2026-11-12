#include "dm.hpp"
#include <mach-o/loader.h>

namespace x86 {

bool load(uptr image) {
    x86::resetScans();
    mach_header_64 header{};
    if (!memory::read(image, &header, sizeof(header)))
        return false;

    if (header.magic != MH_MAGIC_64 || header.cputype != CPU_TYPE_X86_64)
        return false;
    if (!header.sizeofcmds || header.sizeofcmds > 0x100000)
        return false;

    std::vector<uint8_t> cmds(header.sizeofcmds);
    if (!memory::read(image + sizeof(header), cmds.data(), cmds.size()))
        return false;

    std::vector<x86::Segment> parsed;
    x86::uptr preferred = 0;
    if (!x86::commands(cmds.data(), cmds.size(), header.ncmds, parsed, preferred))
        return false;
    if (!preferred)
        return false;

    memory::segments.clear();
    for (const auto& seg : parsed) {
        if (seg.vmaddr < preferred || seg.vmaddr - preferred > UINTPTR_MAX - image)
            return false;
        auto start = image + (seg.vmaddr - preferred);
        if (seg.vmsize > UINTPTR_MAX - start)
            return false;
        memory::segments.push_back({start, static_cast<size_t>(seg.vmsize), seg.name});
    }

    return true;
}

}
