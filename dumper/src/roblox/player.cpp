#include "dm.hpp"

namespace player {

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

    dump::add("Player::LocalPlayer", dump::pointer(service, localPlayer, 0x1800));
    dump::add("Player::Team", dump::pointer(localPlayer, team, 0x1800));
    dump::add("Player::ModelInstance", dump::pointer(localPlayer, character, 0x1800));

    return humanoid;
}

}
