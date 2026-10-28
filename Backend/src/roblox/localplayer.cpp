#include "dm.hpp"
#include <chrono>
#include <mutex>

namespace localplayer {

static Data saved{};
static auto next = std::chrono::steady_clock::time_point{};
static std::mutex lock;

Data get() {
    std::lock_guard<std::mutex> guard(lock);
    auto now = std::chrono::steady_clock::now();
    if (!memory::valid(saved.primitive) || !memory::valid(saved.cam) || now >= next) {
        auto players = services::PlayerService();
        saved.player = memory::read<uptr>(players + Offsets::Player::LocalPlayer);
        saved.character = gov::character(saved.player);
        saved.humanoid = gov::humanoid(saved.character);
        saved.hrp = instance::findFirstChild(saved.character, "HumanoidRootPart");
        saved.primitive = memory::read<uptr>(saved.hrp + Offsets::BasePart::Primitive);
        saved.cam = instance::findFirstChildOfClass(services::WorkspaceService(), "Camera");
        next = now + std::chrono::milliseconds(250);
    }

    return saved;
}

}