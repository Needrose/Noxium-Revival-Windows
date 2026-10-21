#include "dm.hpp"

namespace player {

static uptr pointerField(uptr object, uptr target) {
    return dump::one(dump::matches(object, &target, sizeof(target), 0x1800, 8));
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
    dump::add("Player::LocalPlayer", pointerField(service, localPlayer));

    auto team = instance::walk("game.Teams.Meow");
    dump::add("Player::Team", pointerField(localPlayer, team));

    auto character = instance::findFirstChild(workspace, instance::name(localPlayer));
    dump::add("Player::ModelInstance", pointerField(localPlayer, character));

    auto humanoid = instance::findFirstChild(character, "Humanoid");
    if (instance::className(humanoid) != "Humanoid")
        throw std::runtime_error("couldn't find");

    return humanoid;
}

}
