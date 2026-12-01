#include "dm.hpp"

namespace memory::hooks {

// im gonna make the executor later

bool write(const Hook&, uptr, const void*, size_t) {
    return false;
}

bool install(Hook&, uptr, uptr, std::vector<uint8_t>, uint64_t, const void*, size_t) {
    return false;
}

bool remove(Hook& hook, size_t) {
    hook = {};
    return true;
}

} // namespace memory::hooks
