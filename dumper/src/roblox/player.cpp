#include "dm.hpp"
#include <cmath>
#include <array>

namespace player {

static uptr mouse(uptr player) {
    std::array<uptr, 0x2000 / sizeof(uptr)> data{};

    if (!memory::read(player, data.data(), sizeof(data)))
        dump::couldntFind();

    std::vector<uptr> found;

    for (size_t i = 0; i < data.size(); ++i) {
        if (memory::valid(data[i]) && instance::className(data[i]) == "PlayerMouse")
            found.push_back(i * sizeof(uptr));
    }

    return dump::one(found);
}

static uptr zoom(uptr player, float wanted, uptr other = 0) {
    auto found = dump::matches(player, &wanted, sizeof(wanted), 0x1000);
    if (found.empty()) {
        for (uptr off = 0; off + sizeof(float) <= 0x1000; off += 4) {
            float got = 0;
            if (memory::read(player + off, &got, sizeof(got)) && std::isfinite(got) && std::abs(got - wanted) <= 0.001f)
                found.push_back(off);
        }
    }

    if (found.size() > 1 && other) {
        std::vector<uptr> near;
        for (auto off : found) {
            if (off + 4 == other || other + 4 == off)
                near.push_back(off);
        }
        if (near.size() == 1)
            return near.front();
    }

    return dump::one(found);
}

uptr scan() {
    auto service = services::PlayerService();
    auto workspace = services::WorkspaceService();

    std::vector<uptr> players;

    for (auto inst : instance::children(service)) {
        if (instance::className(inst) == "Player")
            players.push_back(inst);
    }

    auto localPlayer = dump::one(players);
    auto team = instance::walk("game.Teams.Meow");
    auto character = instance::findFirstChild(workspace, instance::name(localPlayer));
    auto humanoid = instance::findFirstChild(character, "Humanoid");

    auto parent = memory::read<uptr>(humanoid + dump::get("Instance::Parent"));
    if (parent != character || instance::className(parent) != "Model")
        dump::couldntFind();

    auto minZoom = zoom(localPlayer, 0.528f);
    auto maxZoom = zoom(localPlayer, 128.0f, minZoom);

    dump::add("Player::LocalPlayer", dump::pointer(service, localPlayer, 0x1800));
    dump::add("Player::Team", dump::pointer(localPlayer, team, 0x1800));
    dump::add("Player::ModelInstance", dump::pointer(localPlayer, character, 0x1800));
    dump::add("Player::Mouse", mouse(localPlayer));
    dump::add("Player::MaxZoomDistance", maxZoom);
    dump::add("Player::MinZoomDistance", minZoom);

    return humanoid;
}

}
