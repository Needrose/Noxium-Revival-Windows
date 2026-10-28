#include "dm.hpp"

static void configshit() {
    config::settings = config::load("../config.jsonc");
}

int main() {
    memory::attach();
    configshit();

    return features::run({
        {config::settings.esp, overlay::run},
        {config::settings.freecam, freecam::run},
        {config::settings.infjump && !config::settings.freecam, infjump::run},
        {config::settings.noclip, noclip::run},
        {config::settings.fly && !config::settings.velocityspeed && !config::settings.freecam, fly::run},
        {config::settings.aimbot && !config::settings.freecam, aimbot::run},
        {config::settings.triggerbot && !config::settings.freecam, triggerbot::run},
        {config::settings.triggerbot && !config::settings.freecam, wallcheck::run},
        {config::settings.velocityspeed && !config::settings.freecam, velocityspeed::run},
        {config::settings.walkspeed, humanoid::run},
        {config::settings.gravity, workspace::run}
    });
}
