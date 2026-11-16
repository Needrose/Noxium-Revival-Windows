#include "dm.hpp"
#include <chrono>

namespace localplayer {

Data get() {
    auto* client = api::current();
    auto& cache = client->player;
    std::lock_guard hold(cache.lock);

    auto game = client->game.load();
    if (!game || gov::game(memory::base()) != game)
        return {};

    auto now = std::chrono::steady_clock::now();
    if (now < cache.next && memory::valid(cache.data.primitive) && memory::valid(cache.data.cam))
        return cache.data;

    auto players = services::PlayerService();
    Data data{};
    data.player = memory::read<uptr>(players + Offsets::Player::LocalPlayer);
    data.character = gov::character(data.player);
    data.humanoid = gov::humanoid(data.character);
    data.hrp = instance::findFirstChild(data.character, "HumanoidRootPart");
    data.primitive = memory::read<uptr>(data.hrp + Offsets::BasePart::Primitive);
    data.cam = instance::findFirstChildOfClass(services::WorkspaceService(), "Camera");

    cache.data = data;
    cache.next = now + std::chrono::milliseconds(250);
    return data;
}

}
