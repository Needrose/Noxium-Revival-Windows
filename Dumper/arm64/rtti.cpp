#include "dm.hpp"
#include <unordered_map>
#include <cxxabi.h>
#include <cstdlib>

namespace rtti {

static std::unordered_map<uptr, std::string> types;

std::string name(uptr object) {
    auto table = memory::read<uptr>(object);
    if (!memory::inImage(table) || table < 16)
        return {};

    auto it = types.find(table);
    if (it != types.end())
        return it->second;

    auto info = memory::read<uptr>(table - 8);
    auto name = memory::read<uptr>(info + 8);
    std::string result;

    if (memory::inImage(name)) {
        auto encoded = memory::rawString(name);
        if (!encoded.empty() && encoded.front() == 'N') {
            int status = 0;
            char* decoded = abi::__cxa_demangle(encoded.c_str(), nullptr, nullptr, &status);
            if (status == 0 && decoded)
                result = decoded;
            std::free(decoded);
        }
    }

    types.emplace(table, result);
    return result;
}

uptr complete(uptr object) {
    auto table = memory::read<uptr>(object);
    auto delta = memory::read<intptr_t>(table - 16);
    if (!memory::inImage(table) || delta > 0 || delta < -0x10000)
        return 0;

    return object + delta;
}

void clear() {
    types.clear();
}

}
