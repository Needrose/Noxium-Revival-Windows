#include "dm.hpp"
#include <chrono>
#include <cmath>

namespace localplayer {

uptr camera() {
    auto workspace = services::WorkspaceService();
    return memory::valid(workspace) ? memory::read<uptr>(workspace + Offsets::Workspace::CurrentCamera) : 0;
}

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
    if (data.character == cache.data.character) {
        data.humanoid = cache.data.humanoid;
        data.hrp = cache.data.hrp;
    }
    if (!memory::valid(data.humanoid) || instance::parent(data.humanoid) != data.character)
        data.humanoid = gov::humanoid(data.character);
    if (!memory::valid(data.hrp) || instance::parent(data.hrp) != data.character)
        data.hrp = instance::findFirstChild(data.character, "HumanoidRootPart");
    data.primitive = memory::read<uptr>(data.hrp + Offsets::BasePart::Primitive);
    data.cam = camera();
    data.gui = cache.data.gui;
    data.uis = cache.data.uis;
    if (!memory::valid(data.gui))
        data.gui = instance::findFirstChildOfClass("game.GuiService");
    if (!memory::valid(data.uis))
        data.uis = instance::findFirstChildOfClass("game.UserInputService");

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
    auto service = get().gui;
    return memory::valid(service) && memory::read(service + Offsets::GuiService::MenuIsOpen, &open, sizeof(open));
}

bool textboxIsFocused(bool& focused) {
    auto service = get().uis;
    uptr state = 0;
    uptr box = 0;
    if (!memory::valid(service) ||
        !memory::read(service + Offsets::UserInputService::WindowInputState, &state, sizeof(state)) ||
        !memory::valid(state) ||
        !memory::read(state + Offsets::WindowInputState::CurrentTextBox, &box, sizeof(box)))
        return false;

    focused = box != 0;
    return true;
}

// rebuilt raycast bc it would be detected on windows
bool mouseHit(const Data& player, visual::Vec3& point) {
    if (!memory::valid(player.cam))
        return false;

    float frame[12];
    if (!memory::read(player.cam + Offsets::Camera::CFrame, frame, sizeof(frame)))
        return false;
    for (float value : frame) {
        if (!std::isfinite(value))
            return false;
    }

    float fov = 0;
    if (!memory::read(player.cam + Offsets::Camera::FieldOfView, &fov, sizeof(fov)) ||
        !std::isfinite(fov) || fov < 0.01f || fov > 3.2f)
        return false;

    visual::State state{};
    visual::Vec2 screen{};
    if (!visual::state(memory::base(), state) || !input::position(state, screen))
        return false;

    float ndcX = screen.x / (state.width * 0.5f) - 1.0f;
    float ndcY = 1.0f - screen.y / (state.height * 0.5f);
    float half = std::tan(fov * 0.5f);
    float aspect = state.width / state.height;

    visual::Vec3 right{frame[0], frame[3], frame[6]};
    visual::Vec3 up{frame[1], frame[4], frame[7]};
    visual::Vec3 back{frame[2], frame[5], frame[8]};
    visual::Vec3 direction{
        right.x * ndcX * half * aspect + up.x * ndcY * half - back.x,
        right.y * ndcX * half * aspect + up.y * ndcY * half - back.y,
        right.z * ndcX * half * aspect + up.z * ndcY * half - back.z
    };
    if (!visual::unit(direction))
        return false;

    visual::Vec3 origin{frame[9], frame[10], frame[11]};
    return wallcheck::raycast(origin, direction, 10000.0f, point);
}

bool teleport(const Data& player, float height) {
    if (!memory::valid(player.primitive))
        return false;

    visual::Vec3 point{};
    if (!mouseHit(player, point))
        return false;

    float frame[12];
    if (!memory::read(player.primitive + Offsets::Primitive::CFrame, frame, sizeof(frame)))
        return false;

    frame[9] = point.x;
    frame[10] = point.y + height;
    frame[11] = point.z;

    return moveTo(player, frame);
}

// writing the position and velocity 10000 times somehow works
static constexpr int writes = 10000;

bool moveTo(const Data& player, const float* frame) {
    if (!memory::valid(player.primitive))
        return false;

    for (int i = 0; i < 12; ++i) {
        if (!std::isfinite(frame[i]))
            return false;
    }

    visual::Vec3 position{frame[9], frame[10], frame[11]};
    visual::Vec3 velocity{};

    return memory::writeSpam(player.primitive + Offsets::Primitive::Position, position, writes) &&
        memory::writeSpam(player.primitive + Offsets::Primitive::AssemblyLinearVelocity, velocity, writes);
}

}
