#include "dm.hpp"
#include <random>

uint32_t arc4random_uniform(uint32_t upper) {
    if (upper <= 1)
        return 0;

    thread_local std::mt19937 rng{std::random_device{}()};
    return std::uniform_int_distribution<uint32_t>(0, upper - 1)(rng);
}
