#include "dm.hpp"

int main(int argc, char** argv) {
    if (!memory::select(argc, argv))
        return 1;
    if (!memory::attach())
        return 1;
    config::settings = config::load(CONFIG_PATH);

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
