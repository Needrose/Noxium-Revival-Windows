#include "dm.hpp"
#include <array>
#include <atomic>
#include <chrono>
#include <thread>

namespace features {

struct Binding {
    bool enabled;
    int key;
};

static std::array<std::atomic_bool, 7> states{};

static const std::array<Binding, 7>& bindings() {
    static const std::array<Binding, 7> keys{{
        {config::settings.esp, config::settings.espToggle},
        {config::settings.aimbot, config::settings.aimbotToggle},
        {config::settings.triggerbot, config::settings.triggerbotToggle},
        {config::settings.fly, config::settings.flyToggle},
        {config::settings.freecam, config::settings.freecamToggle},
        {config::settings.infjump, config::settings.infjumpToggle},
        {config::settings.noclip, config::settings.noclipToggle}
    }};
    return keys;
}

bool available(Name name) {
    auto binding = bindings()[static_cast<size_t>(name)];
    return binding.enabled || binding.key >= 0;
}

bool on(Name name) {
    bool enabled = states[static_cast<size_t>(name)].load();
    if (name == Name::Freecam || name == Name::Esp || name == Name::Noclip)
        return enabled;
    if (name == Name::Fly && config::settings.velocityspeed)
        return false;
    return enabled && !states[static_cast<size_t>(Name::Freecam)].load();
}

static void listen() {
    const auto& keys = bindings();

    while (true) {
        bool focused = input::focused();
        for (size_t i = 0; i < keys.size(); ++i) {
            if (keys[i].key < 0 || !input::pressed(keys[i].key) || !focused)
                continue;

            bool enabled = !states[i].load();
            states[i] = enabled;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}

int run(std::initializer_list<Feature> features) {
    const auto& keys = bindings();
    for (size_t i = 0; i < keys.size(); ++i)
        states[i] = keys[i].enabled;
    std::thread(listen).detach();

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
