#include "dm.hpp"

namespace rig {

// rigtype checker
Type type(uptr humanoid) {
    if (!memory::valid(humanoid))
        return Type::Unknown;

    int32_t value;
    if (!memory::read(humanoid + Offsets::Humanoid::RigType, &value, sizeof(value)))
        return Type::Unknown;

    if (value == 0)
        return Type::R6;
    if (value == 1)
        return Type::R15;

    return Type::Unknown;
}

bool bodyPart(const std::string& name, Type type) {
    static const char* r6Parts[] = { // https://create.roblox.com/docs/reference/engine/enums/BodyPart
        "Head",
        "Torso",
        "Left Arm",
        "Right Arm",
        "Left Leg",
        "Right Leg"
    };
    static const char* r15Parts[] = { // https://create.roblox.com/docs/reference/engine/enums/BodyPartR15
        "Head",
        "UpperTorso",
        "LowerTorso",
        "LeftUpperArm",
        "RightUpperArm",
        "LeftLowerArm",
        "RightLowerArm",
        "LeftHand",
        "RightHand",
        "LeftUpperLeg",
        "RightUpperLeg",
        "LeftLowerLeg",
        "RightLowerLeg",
        "LeftFoot",
        "RightFoot"
    };

    if (type == Type::R6) {
        for (auto part : r6Parts) {
            if (name == part)
                return true;
        }
    }

    if (type == Type::R15) {
        for (auto part : r15Parts) {
            if (name == part)
                return true;
        }
    }

    return false;
}

}
