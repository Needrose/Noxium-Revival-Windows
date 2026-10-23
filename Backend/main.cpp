#include "dm.hpp"

static void configshit() {
    config::settings = config::load("../config.jsonc");
}

int main() {
    memory::attach();
    configshit();

    return features::run({
        {config::settings.esp, overlay::run},
        {config::settings.fly, fly::run},
        {config::settings.aimbot, aimbot::run},
        {config::settings.walkspeed, humanoid::run}
    });
}
