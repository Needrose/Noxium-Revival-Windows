#include "dm.hpp"
#include <cmath>

namespace freecam {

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
static thread_local visual::Vec3 offset{};
static thread_local visual::Vec3 playerPos{};
static thread_local visual::Vec3 savedOffset{};
static thread_local bool savedAutoRotate = false;
static thread_local bool savedPlatformStand = false;
static thread_local bool savedSit = false;
static thread_local bool savedStateMachine = false;
static thread_local bool active = false;
static thread_local Smooth smooth;
static thread_local uint64_t epoch = 0;

// this saves everything that gets changed
static bool save(const localplayer::Data& player) {
    if (!memory::read(player.humanoid + Offsets::Humanoid::CameraOffset, &savedOffset, sizeof(savedOffset)))
        return false;

    basepart::Data root{};
    if (!basepart::read(player.hrp, root))
        return false;

    offset = savedOffset;
    playerPos = root.pos;

    savedAutoRotate = memory::read<bool>(player.humanoid + Offsets::Humanoid::AutoRotate);
    savedPlatformStand = memory::read<bool>(player.humanoid + Offsets::Humanoid::PlatformStand);
    savedSit = memory::read<bool>(player.humanoid + Offsets::Humanoid::Sit);
    savedStateMachine = memory::read<bool>(player.humanoid + Offsets::Humanoid::EvaluateStateMachine);

    humanoid = player.humanoid;
    primitive = player.primitive;
    epoch = api::current()->epoch;
    return true;
}

// storation 
void reset() {
    if (active && memory::valid(humanoid) && epoch == api::current()->epoch &&
        gov::game(memory::base()) == api::current()->game && localplayer::get().humanoid == humanoid) {
        memory::write(humanoid + Offsets::Humanoid::CameraOffset, savedOffset);
        memory::write(humanoid + Offsets::Humanoid::AutoRotate, savedAutoRotate);
        memory::write(humanoid + Offsets::Humanoid::PlatformStand, savedPlatformStand);
        memory::write(humanoid + Offsets::Humanoid::Sit, savedSit);
        memory::write(humanoid + Offsets::Humanoid::EvaluateStateMachine, savedStateMachine);
    }

    active = false;
    humanoid = 0;
    primitive = 0;
    smooth.reset();
}

bool update(float x, float y, float z, float seconds) {
    if (epoch != api::current()->epoch) {
        active = false;
        reset();
    }
    auto player = localplayer::get();
    if (!memory::valid(player.humanoid) || !memory::valid(player.hrp) ||
        !memory::valid(player.primitive) || !memory::valid(player.cam)) {
        return false;
    }
    if (player.humanoid != humanoid || player.primitive != primitive) {
        reset();
        if (!save(player))
            return false;
    }

    // this keeps the player standing in one spot (yes i know it's a fuckcluster of writes just to keep the player from moving but it works)
    // ps: if anybody can recommend a better way then that would be amazing. also no, you can't set anchored, you can only read it 
    active = true;
    memory::write(player.humanoid + Offsets::Humanoid::AutoRotate, false);
    memory::write(player.humanoid + Offsets::Humanoid::PlatformStand, false);
    memory::write(player.humanoid + Offsets::Humanoid::Sit, false);
    memory::write(player.humanoid + Offsets::Humanoid::Jump, false);
    memory::write(player.humanoid + Offsets::Humanoid::EvaluateStateMachine, false);
    memory::write(player.humanoid + Offsets::Humanoid::MoveDirection, visual::Vec3{});
    memory::write(player.primitive + Offsets::Primitive::AssemblyLinearVelocity, visual::Vec3{});
    memory::write(player.primitive + Offsets::Primitive::AssemblyAngularVelocity, visual::Vec3{});

    float frame[12];
    if (!memory::read(player.cam + Offsets::Camera::CFrame, frame, sizeof(frame)))
        return false;

    basepart::Data root{};
    if (!basepart::read(player.hrp, root))
        return false;

    // this is here because it moves the camera the opposite way if the player gets moved so the camera doesn't move with the player
    offset.x -= root.pos.x - playerPos.x;
    offset.y -= root.pos.y - playerPos.y;
    offset.z -= root.pos.z - playerPos.z;
    playerPos = root.pos;

    auto velocity = smooth.update(seconds, {x, y, z});
    visual::Vec3 move{
        frame[0] * velocity.x - frame[2] * velocity.z,
        frame[3] * velocity.x + velocity.y - frame[5] * velocity.z,
        frame[6] * velocity.x - frame[8] * velocity.z
    };

    float distance = config::current().freecam.speed * seconds;
    offset.x += move.x * distance;
    offset.y += move.y * distance;
    offset.z += move.z * distance;
    return memory::write(player.humanoid + Offsets::Humanoid::CameraOffset, offset);
}

}
