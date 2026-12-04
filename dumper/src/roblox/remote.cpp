#include "dm.hpp"

namespace remote {

void scan() {
    if (!arch::isX86())
        dump::add(arm64::remote());
}

}
