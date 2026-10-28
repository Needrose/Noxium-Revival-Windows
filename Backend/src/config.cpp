





////////////////////////////////////////////////////////
////////////////////////////
//////////////
// PLEASE USE 'config.jsonc' TO EDIT THE CONFIG OPTIONS             <---------------------------------
//////////////
////////////////////////////
////////////////////////////////////////////////////////
// -yeenrux






#include "dm.hpp"
#include <fstream>

// I reuse this file in most of my c++ projects instead of making a new json parser every time (yes I have versions for other languages too)

namespace config {

Data settings;

static std::string section(const std::string& text, const std::string& name) {
    auto start = text.find('"' + name + '"');
    start = text.find('{', start) + 1;
    auto end = text.find('}', start);
    return text.substr(start, end - start);
}

static std::string value(const std::string& text, const std::string& name) {
    auto start = text.find('"' + name + '"');
    start = text.find(':', start) + 1;
    auto end = text.find_first_of(",\n}", start);
    return text.substr(start, end - start);
}

static bool boolean(const std::string& text, const std::string& name) {
    return value(text, name).find("true") != std::string::npos;
}

static float number(const std::string& text, const std::string& name) {
    return std::stof(value(text, name));
}

Data load(const std::string& path) {
    std::ifstream file(path);
    std::string text{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    Data out;

    auto esp = section(text, "esp");
    out.esp = boolean(esp, "enabled");
    out.stabilizer = boolean(esp, "stabilizer");
    out.smoothing = boolean(esp, "smoothing");

    auto aimbot = section(text, "aimbot");
    out.aimbot = boolean(aimbot, "enabled");
    out.aimbotTeamcheck = boolean(aimbot, "teamcheck");
    out.aimbotAlivecheck = boolean(aimbot, "alivecheck");
    out.aimbotTrigger = number(aimbot, "trigger");

    auto triggerbot = section(text, "triggerbot");
    out.triggerbot = boolean(triggerbot, "enabled");
    out.triggerbotTeamcheck = boolean(triggerbot, "teamcheck");
    out.triggerbotAlivecheck = boolean(triggerbot, "alivecheck");
    out.triggerbotDelay = number(triggerbot, "delay");
    out.triggerbotRandomizedDelay = boolean(triggerbot, "randomized_delay");
    out.triggerbotRandomizedReactionTime = boolean(triggerbot, "randomized_reaction_time");

    auto freecam = section(text, "freecam");
    out.freecam = boolean(freecam, "enabled");
    out.freecamSpeed = number(freecam, "speed");

    auto infjump = section(text, "infjump");
    out.infjump = boolean(infjump, "enabled");

    auto noclip = section(text, "noclip");
    out.noclip = boolean(noclip, "enabled");

    auto gravity = section(text, "gravity");
    out.gravity = boolean(gravity, "enabled");
    out.gravityValue = number(gravity, "value");

    auto fly = section(text, "fly");
    out.fly = boolean(fly, "enabled");
    out.flySpeed = number(fly, "speed");
    out.flyHover = number(fly, "hover");
    out.flyForward = number(fly, "forward");
    out.flyLeft = number(fly, "left");
    out.flyBackward = number(fly, "back");
    out.flyRight = number(fly, "right");
    out.flyUp = number(fly, "up");
    out.flyDown = number(fly, "down");

    auto walkspeed = section(text, "walkspeed");
    out.walkspeed = boolean(walkspeed, "enabled");
    out.walkspeedSpeed = number(walkspeed, "speed");

    auto velocityspeed = section(text, "velocityspeed");
    out.velocityspeed = boolean(velocityspeed, "enabled");
    out.velocityspeedSpeed = number(velocityspeed, "speed");
    return out;
}

}
