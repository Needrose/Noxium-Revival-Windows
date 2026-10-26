#include "dm.hpp"

namespace workspace {

int run(bool) {
    gravity::set(config::settings.gravityValue);
    return 0;
}

}