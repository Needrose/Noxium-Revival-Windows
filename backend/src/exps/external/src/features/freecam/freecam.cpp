#include "dm.hpp"
#include <cmath>
#include <thread>
#include <algorithm>
#include <chrono>

namespace freecam {

// we check if the menu is open because we can't refresh player zoom if we are in the menu
static bool waitMenu(bool open) {
    for (int i = 0; i < 25; ++i) {
        bool value = false;
        if (!localplayer::menuIsOpened(value))
            return false;
        if (value == open)
            return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    return false;
}

// basically we press O which updates the characters camera to the new min and max zoom distances
static bool refreshZoom() {
    bool open = false;
    if (!localplayer::menuIsOpened(open))
        return false;
    if (!open)
        return input::tap(0x1f); // o

    if (!input::tap(0x35) || !waitMenu(false)) // escape
        return false;

    bool updated = input::tap(0x1f); // o
    bool reopened = input::tap(0x35) && waitMenu(true); // escape
    return updated && reopened;
}

// camera start and stop smoothly like how roblox studios camera is
struct Smooth {
    visual::Vec3 pos{};
    visual::Vec3 velocity{};

    static void axis(float seconds, float goal, float& pos, float& velocity) {
        float speed = 1.5f * 6.283185307f;
        float startPos = pos;
        float startVelocity = velocity;
        float difference = goal - startPos;
        float decay = std::exp(-speed * seconds);

        pos = goal + (startVelocity * seconds - difference * (speed * seconds + 1)) * decay;
        velocity = (speed * seconds * (difference * speed - startVelocity) + startVelocity) * decay;
    }

    visual::Vec3 update(float seconds, visual::Vec3 goal) {
        axis(seconds, goal.x, pos.x, velocity.x);
        axis(seconds, goal.y, pos.y, velocity.y);
        axis(seconds, goal.z, pos.z, velocity.z);
        return pos;
    }

    void reset() {
        pos = {};
        velocity = {};
    }
};

static thread_local uptr humanoid = 0;
static thread_local uptr primitive = 0;
static thread_local uptr zoomPlayer = 0;
static thread_local float savedMin = 0;
static thread_local float savedMax = 0;
static thread_local float savedZoom = 0;
static thread_local visual::Vec3 position{};
static thread_local visual::Vec3 savedOffset{};
static thread_local bool savedAutoRotate = false;
static thread_local bool savedStateMachine = false;
static thread_local bool active = false;
static thread_local Smooth smooth;
static thread_local uint64_t epoch = 0;

// this saves everything that gets changed
static bool save(const localplayer::Data& player, const basepart::Data& root) {
    if (!memory::read(player.humanoid + Offsets::Humanoid::CameraOffset, &savedOffset, sizeof(savedOffset)))
        return false;

    if (!memory::read(player.humanoid + Offsets::Humanoid::AutoRotate, &savedAutoRotate, sizeof(savedAutoRotate)) ||
        !memory::read(player.humanoid + Offsets::Humanoid::EvaluateStateMachine, &savedStateMachine, sizeof(savedStateMachine)))
        return false;

    if (!memory::read(player.player + Offsets::Player::MinZoomDistance, &savedMin, sizeof(savedMin)) ||
        !memory::read(player.player + Offsets::Player::MaxZoomDistance, &savedMax, sizeof(savedMax)))
        return false;
    if (!std::isfinite(savedMin) || !std::isfinite(savedMax) || savedMin < 0 || savedMax < savedMin)
        return false;

    float distance = 0;
    if (!localplayer::zoom(distance))
        return false;

    savedZoom = std::clamp(distance, savedMin, savedMax);
    zoomPlayer = player.player;
    position = basepart::world(root, savedOffset);
    humanoid = player.humanoid;
    primitive = player.primitive;
    epoch = api::current()->epoch;
    return true;
}

// storation 
void reset() {
    if (active && epoch == api::current()->epoch && gov::game(memory::base()) == api::current()->game) {
        auto player = localplayer::get();
        if (memory::valid(humanoid) && player.humanoid == humanoid) {
            memory::write(humanoid + Offsets::Humanoid::CameraOffset, savedOffset);
            memory::write(humanoid + Offsets::Humanoid::AutoRotate, savedAutoRotate);
            memory::write(humanoid + Offsets::Humanoid::EvaluateStateMachine, savedStateMachine);
        }

        if (memory::valid(zoomPlayer) && player.player == zoomPlayer) {
            memory::write(zoomPlayer + Offsets::Player::MaxZoomDistance, savedZoom);
            memory::write(zoomPlayer + Offsets::Player::MinZoomDistance, savedZoom);
            refreshZoom();
            std::this_thread::sleep_for(std::chrono::milliseconds(50));

            if (epoch == api::current()->epoch && gov::game(memory::base()) == api::current()->game &&
                localplayer::get().player == zoomPlayer) {
                memory::write(zoomPlayer + Offsets::Player::MaxZoomDistance, savedMax);
                memory::write(zoomPlayer + Offsets::Player::MinZoomDistance, savedMin);
            }
        }
    }

    active = false;
    humanoid = 0;
    primitive = 0;
    zoomPlayer = 0;
    smooth.reset();
}

bool update(float x, float y, float z, float seconds) {
    if (epoch != api::current()->epoch) {
        active = false;
        reset();
    }
    auto player = localplayer::get();
    if (!memory::valid(player.player) || !memory::valid(player.humanoid) || !memory::valid(player.hrp) ||
        !memory::valid(player.primitive) || !memory::valid(player.cam)) {
        return false;
    }

    float frame[12];
    if (!memory::read(player.cam + Offsets::Camera::CFrame, frame, sizeof(frame)))
        return false;

    basepart::Data root{};
    if (!basepart::read(player.hrp, root))
        return false;

    if (player.humanoid != humanoid || player.primitive != primitive) {
        reset();
        if (!save(player, root))
            return false;
    }

    auto velocity = smooth.update(seconds, {x, y, z});
    visual::Vec3 move{
        frame[0] * velocity.x - frame[2] * velocity.z,
        frame[3] * velocity.x + velocity.y - frame[5] * velocity.z,
        frame[6] * velocity.x - frame[8] * velocity.z
    };

    float distance = config::current().freecam.speed * seconds;
    visual::Vec3 next{
        position.x + move.x * distance,
        position.y + move.y * distance,
        position.z + move.z * distance
    };

    // keep the follow point in world space so it stays put when the character moves (limnixz recommended this)
    auto offset = basepart::local(root, next);
    if (!std::isfinite(offset.x) || !std::isfinite(offset.y) || !std::isfinite(offset.z))
        return false;
    if (!memory::write(player.humanoid + Offsets::Humanoid::CameraOffset, offset))
        return false;

    position = next;

    if (!active) {
        active = true;
        if (!memory::write(zoomPlayer + Offsets::Player::MaxZoomDistance, 0.0f) ||
            !memory::write(zoomPlayer + Offsets::Player::MinZoomDistance, 0.0f) ||
            !memory::write(humanoid + Offsets::Humanoid::AutoRotate, false) ||
            !memory::write(humanoid + Offsets::Humanoid::EvaluateStateMachine, false))
            return false;
        if (!refreshZoom())
            return false;
    }

    memory::write(player.primitive + Offsets::Primitive::AssemblyLinearVelocity, visual::Vec3{});
    memory::write(player.primitive + Offsets::Primitive::AssemblyAngularVelocity, visual::Vec3{});

    return true;
}

}
