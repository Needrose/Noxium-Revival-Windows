#include "dm.hpp"

namespace instance {

std::string name(uptr inst) { // arm
    auto base = memory::read<uptr>(inst + Offsets::Instance::NameContainer);
    if (!memory::valid(base))
        return {};

    return memory::readString(base + Offsets::Instance::Name);
}

std::string className(uptr inst) { // arm
    auto d = memory::read<uptr>(inst + Offsets::Instance::ClassDescriptor);
    if (!memory::valid(d))
        return {};

    auto ptr = memory::read<uptr>(d + Offsets::Instance::ClassName);
    if (!memory::valid(ptr))
        return {};

    return memory::readString(ptr);
}

std::vector<uptr> children(uptr inst) { // arm
    std::vector<uptr> out;

    auto list = memory::read<uptr>(inst + Offsets::Instance::ChildrenStart);
    if (!memory::valid(list))
        return out;

    auto start = memory::read<uptr>(list);
    auto end = memory::read<uptr>(list + 0x8);

    if (!memory::valid(start))
        return out;
    if (!memory::valid(end))
        return out;
    if (end <= start)
        return out;
    if (end - start > 0x200000)
        return out;

    for (uptr at = start; at < end; at += 0x10) {
        uptr child = memory::read<uptr>(at);
        if (memory::valid(child))
            out.push_back(child);
    }

    return out;
}


// this is basically like https://create.roblox.com/docs/reference/engine/classes/Instance#FindFirstChild
uptr findFirstChild(uptr inst, const std::string& wanted) {
    for (auto child : children(inst)) {
        if (name(child) == wanted)
            return child;
    }

    return 0;
}

// this is also basically like https://create.roblox.com/docs/reference/engine/classes/Instance#FindFirstChildOfClass
uptr findFirstChildOfClass(uptr inst, const std::string& wanted) {
    for (auto child : children(inst)) {
        if (className(child) == wanted)
            return child;
    }

    return 0;
}

// same thing as walk but checks class names
uptr findFirstChildOfClass(const std::string& path) {
    auto game = gov::game(memory::base());
    if (!memory::valid(game))
        return 0;

    uptr cur = game;
    size_t i = 0;

    while (i < path.size()) {
        auto dot = path.find('.', i);
        auto step = path.substr(i, dot == std::string::npos ? std::string::npos : dot - i);

        if (i != 0 || step != "game") {
            cur = findFirstChildOfClass(cur, step);
            if (!cur)
                return 0;
        }

        if (dot == std::string::npos)
            break;
        i = dot + 1;
    }

    return cur;
}

// this starts at game so u can do shit like '("game.Workspace")'
uptr walk(const std::string& path) {
    auto game = gov::game(memory::base());
    return walk(game, path);
}

// this starts at whatever instance u give it like for example '(character, "HumanoidRootPart")'
uptr walk(uptr inst, const std::string& path) {
    if (!memory::valid(inst))
        return 0;

    uptr cur = inst;
    size_t i = 0;

    while (i < path.size()) {
        auto dot = path.find('.', i);
        auto step = path.substr(i, dot == std::string::npos ? std::string::npos : dot - i);

        if (i != 0 || step != "game") {
            cur = findFirstChild(cur, step);
            if (!cur)
                return 0;
        }

        if (dot == std::string::npos)
            break;
        i = dot + 1;
    }

    return cur;
}

}
