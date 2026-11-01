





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

static void range(const std::string& text, const std::string& name, int& min, int& max) {
    auto v = value(text, name);
    auto start = v.find('"') + 1;
    auto dash = v.find('-', start);
    min = std::stoi(v.substr(start, dash - start));
    max = std::stoi(v.substr(dash + 1));
}

Data load(const std::string& path) {
    std::ifstream file(path);
    std::string text{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    Data out;

    auto esp = section(text, "esp");
    out.esp = boolean(esp, "enabled");
    out.espToggle = number(esp, "toggle");
    out.stabilizer = boolean(esp, "stabilizer");
    out.smoothing = boolean(esp, "smoothing");
    out.espLocalplayer = boolean(esp, "allow_localplayer");
    out.espLocalplayerTeam = boolean(esp, "allow_localplayer_team");
    out.espHumanoids = boolean(esp, "humanoids");

    auto aimbot = section(text, "aimbot");
    out.aimbot = boolean(aimbot, "enabled");
    out.aimbotToggle = number(aimbot, "toggle");
    out.aimbotTeamcheck = boolean(aimbot, "teamcheck");
    out.aimbotAlivecheck = boolean(aimbot, "alivecheck");
    out.aimbotTrigger = number(aimbot, "trigger");
    auto part = value(aimbot, "part");
    auto start = part.find('"');
    out.aimbotPart = part.substr(start + 1, part.find('"', start + 1) - start - 1);
    out.aimbotHumanoids = boolean(aimbot, "humanoids");

    auto fovcircle = section(text, "fovcircle");
    out.fovCircle = boolean(fovcircle, "enabled");
    out.fovRadius = number(fovcircle, "radius");
    out.fovThickness = number(fovcircle, "thickness");

    auto triggerbot = section(text, "triggerbot");
    out.triggerbot = boolean(triggerbot, "enabled");
    out.triggerbotToggle = number(triggerbot, "toggle");
    out.triggerbotTeamcheck = boolean(triggerbot, "teamcheck");
    out.triggerbotAlivecheck = boolean(triggerbot, "alivecheck");
    out.triggerbotDelay = number(triggerbot, "delay");
    out.triggerbotRandomizedDelay = boolean(triggerbot, "randomized_delay");
    range(triggerbot, "randomized_delay_range", out.triggerbotDelayMin, out.triggerbotDelayMax);
    out.triggerbotRandomizedReactionTime = boolean(triggerbot, "randomized_reaction_time");
    range(triggerbot, "randomized_reaction_time_range", out.triggerbotReactionMin, out.triggerbotReactionMax);
    out.triggerbotHumanoids = boolean(triggerbot, "humanoids");

    auto freecam = section(text, "freecam");
    out.freecam = boolean(freecam, "enabled");
    out.freecamToggle = number(freecam, "toggle");
    out.freecamSpeed = number(freecam, "speed");

    auto infjump = section(text, "infjump");
    out.infjump = boolean(infjump, "enabled");
    out.infjumpToggle = number(infjump, "toggle");

    auto noclip = section(text, "noclip");
    out.noclip = boolean(noclip, "enabled");
    out.noclipToggle = number(noclip, "toggle");

    auto gravity = section(text, "gravity");
    out.gravity = boolean(gravity, "enabled");
    out.gravityValue = number(gravity, "value");

    auto fly = section(text, "fly");
    out.fly = boolean(fly, "enabled");
    out.flyToggle = number(fly, "toggle");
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

    auto jumppower = section(text, "jumppower");
    out.jumppower = boolean(jumppower, "enabled");
    out.jumppowerValue = number(jumppower, "value");

    auto jumpheight = section(text, "jumpheight");
    out.jumpheight = boolean(jumpheight, "enabled");
    out.jumpheightValue = number(jumpheight, "value");

    auto usejumppower = section(text, "usejumppower");
    out.usejumppower = boolean(usejumppower, "enabled");
    out.usejumppowerValue = boolean(usejumppower, "value");

    auto velocityspeed = section(text, "velocityspeed");
    out.velocityspeed = boolean(velocityspeed, "enabled");
    out.velocityspeedSpeed = number(velocityspeed, "speed");
    return out;
}

}
