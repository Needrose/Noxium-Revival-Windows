#include "dm.hpp"
#include <thread>

// this is a config related file

namespace features {

int run(std::initializer_list<Feature> features) {
    Feature first{};

    for (auto feature : features) {
        if (!feature.enabled)
            continue;
        if (!first.run) {
            first = feature;
            continue;
        }

        std::thread([feature] {
            feature.run(true);
        }).detach();
    }

    if (!first.run)
        return 0;

    return first.run(false);
}

}
