#include "dm.hpp"

static void configshit() {
    config::settings = config::load("../config.jsonc");
}

int main() {
    memory::attach();
    configshit();

    //rbxPrint(output, "test");
    //rbxPrint(info, "test");
    //rbxPrint(warn, "test");
    //rbxPrint(error, "test");

    return features::run({
        {features::available(features::Name::Esp) || config::settings.fovCircle, overlay::run},
        {features::available(features::Name::Freecam), freecam::run},
        {features::available(features::Name::Infjump), infjump::run},
        {features::available(features::Name::Noclip), noclip::run},
        {features::available(features::Name::Fly), fly::run},
        {features::available(features::Name::Aimbot), aimbot::run},
        {features::available(features::Name::Triggerbot), triggerbot::run},
        {features::available(features::Name::Triggerbot), wallcheck::run},
        {config::settings.velocityspeed, velocityspeed::run},
        {config::settings.walkspeed || config::settings.jumppower || config::settings.jumpheight || config::settings.usejumppower, humanoid::run},
        {config::settings.gravity, workspace::run}
    });
}
