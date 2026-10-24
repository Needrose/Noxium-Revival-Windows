#include "dm.hpp"

// i wanna do more errors later but i'm tired as fuck 

namespace dump {

[[noreturn]] void couldntFind() {
    throw std::runtime_error("couldn't find");
}

}
