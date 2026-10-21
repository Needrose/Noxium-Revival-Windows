#include "dm.hpp"

namespace humanoid {

static uptr floatField(uptr object, float value) {
    return dump::one(dump::matches(object, &value, sizeof(value), 0x1000));
}

static uptr rigType(uptr humanoid) {
    auto workspace = services::WorkspaceService();
    auto r6 = instance::findFirstChild(workspace, "Humanoid");
    auto rig = instance::walk(workspace, "Rig.Humanoid");

    std::vector<uptr> found;

    for (uptr off = 0x100; off < 0x200; off += 4) {
        int a = -1, b = -1, c = -1;
        if (!memory::read(humanoid + off, &a, sizeof(a)))
            continue;
        if (!memory::read(r6 + off, &b, sizeof(b)))
            continue;
        if (!memory::read(rig + off, &c, sizeof(c)))
            continue;
        if (a == 1 && b == 0 && c == 0)
            found.push_back(off);
    }

    return dump::one(found);
}

void scan(uptr humanoid) {
    dump::add("Humanoid::Health", floatField(humanoid, 52.382f));
    dump::add("Humanoid::MaxHealth", floatField(humanoid, 88.817f));

    float speed = 18.827f;
    auto speeds = dump::matches(humanoid, &speed, sizeof(speed), 0x1000);

    if (speeds.size() != 2)
        throw std::runtime_error("couldn't find");

    dump::add("Humanoid::Walkspeed", speeds[0]);
    dump::add("Humanoid::WalkspeedCheck", speeds[1]);
    dump::add("Humanoid::RigType", rigType(humanoid));
    dump::check();
}

}
