#include "dm.hpp"
#include <chrono>
#include <cmath>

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

bool zoom(float& distance) {
    auto player = get();
    if (!memory::valid(player.humanoid) || !memory::valid(player.cam))
        return false;

    basepart::Data root{};
    visual::Vec3 offset{}, camera{};
    if (!basepart::read(player.hrp, root) ||
        !memory::read(player.humanoid + Offsets::Humanoid::CameraOffset, &offset, sizeof(offset)) ||
        !memory::read(player.cam + Offsets::Camera::CFrame + 9 * sizeof(float), &camera, sizeof(camera)))
        return false;

    auto focus = basepart::world(root, {offset.x, offset.y + 1.5f, offset.z});
    float value = std::hypot(camera.x - focus.x, camera.y - focus.y, camera.z - focus.z);
    if (!std::isfinite(value))
        return false;

    distance = value;
    return true;
}

bool menuIsOpened(bool& open) {
    auto service = instance::findFirstChildOfClass("game.GuiService");
    return memory::valid(service) && memory::read(service + Offsets::GuiService::MenuIsOpen, &open, sizeof(open));
}

}
