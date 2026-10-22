#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <mach/mach.h>
#include "offsets.hpp"

namespace memory {

using uptr = uintptr_t;

bool valid(uptr addr);
bool read(uptr addr, void* out, size_t size);
bool write(uptr addr, const void* in, size_t size);
std::string readString(uptr addr);
void setTask(task_t t);
task_t machTask();

bool attach();
uptr base();

template <typename T>
T read(uptr addr) {
    T v{};
    memory::read(addr, &v, sizeof(T));
    return v;
}

template <typename T>
bool write(uptr addr, T v) {
    return memory::write(addr, &v, sizeof(T));
}

}

namespace gov {

using uptr = uintptr_t;

uptr game(uptr base);
std::vector<uptr> players();
uptr localPlayer();
uptr character(uptr player);
uptr localPlayerCharacter();
uptr localPlayerCam();
uptr humanoid(uptr character);

}

namespace rig {

using uptr = uintptr_t;

enum class Type : int32_t {
    R6,
    R15,
    Unknown
};

Type type(uptr humanoid);
bool bodyPart(const std::string& name, Type type);

}

namespace services {

using uptr = uintptr_t;

uptr WorkspaceService();
uptr PlayerService();
uptr ReplicatedStorageService();
uptr TeamsService();

}

namespace visual {

using uptr = uintptr_t;

struct Vec2 {
    float x;
    float y;
};

struct Vec3 {
    float x;
    float y;
    float z;
};

struct State {
    float matrix[16];
    float width;
    float height;
};

bool state(uptr base, State& out);
bool project(const State& state, const Vec3& world, Vec2& out);

}

namespace basepart {

using uptr = uintptr_t;

struct Data {
    visual::Vec3 pos;
    visual::Vec3 size;
    float rotation[9];
};

bool read(uptr part, Data& out);
visual::Vec3 world(const Data& part, const visual::Vec3& point);

}

namespace instance {

using uptr = uintptr_t;

std::string name(uptr inst);
std::string className(uptr inst);
std::vector<uptr> children(uptr inst);
uptr findFirstChild(uptr inst, const std::string& wanted);
uptr walk(const std::string& path);
uptr walk(uptr inst, const std::string& path);

}

namespace modules {

using uptr = uintptr_t;

float walkspeed(uptr humanoid);
bool walkspeed(uptr humanoid, float speed);

}

namespace esp {

using uptr = uintptr_t;

struct Settings {
    bool stabilizer = true;
    float smoothing = 0.35f;
    float snapDistance = 8.0f;
    float idleSpeed = 0.5f;
    int idleFrames = 6;
};

struct Rect {
    float x = 0;
    float y = 0;
    float width = 0;
    float height = 0;
};

struct Frame {
    std::string name;
    Rect box;
    float health = 0;
    float maxHealth = 0;
    float width = 0;
    float height = 0;
    bool visible = false;
};

extern Settings settings;

bool partBox(const basepart::Data& part, const visual::State& state, Rect& out);
std::vector<Frame> frames(uptr base);

}

namespace overlay {

int run();

}

namespace camera {

using uptr = uintptr_t;

bool aim(uptr cam, const visual::Vec3& point);

}

namespace aimbot {

using uptr = uintptr_t;

bool update(uptr base, uptr& target);
int run();

}

namespace fly {

using uptr = uintptr_t;

void reset();
bool update(float x, float y, float z);
int run();

}