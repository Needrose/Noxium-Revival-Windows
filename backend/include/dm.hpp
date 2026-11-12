#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <initializer_list>
#include <mach/mach.h>

#if defined(NOX_X86) || defined(__x86_64__)
#include "offsets-x86.hpp"
#else
#include "offsets-arm.hpp"
#endif

enum PrintType {
    output,
    info,
    warn,
    error
};

struct Data {
    uintptr_t printAddr;
    uintptr_t self;
    uintptr_t detach;
    PrintType type;
    uintptr_t thread;
    uintptr_t text;
    char format[3];
};

int rbxPrint(PrintType type, const std::string& text);

namespace config {

struct Data {
    bool esp;
    bool stabilizer;
    bool smoothing;
    bool espLocalplayer;
    bool espLocalplayerTeam;
    bool espHumanoids;
    int espToggle;

    bool aimbot;
    bool aimbotTeamcheck;
    bool aimbotAlivecheck;
    int aimbotTrigger;
    std::string aimbotPart;
    bool aimbotHumanoids;
    int aimbotToggle;

    bool fovCircle;
    float fovRadius;
    float fovThickness;

    bool triggerbot;
    bool triggerbotTeamcheck;
    bool triggerbotAlivecheck;
    int triggerbotDelay;
    bool triggerbotRandomizedDelay;
    int triggerbotDelayMin;
    int triggerbotDelayMax;
    bool triggerbotRandomizedReactionTime;
    int triggerbotReactionMin;
    int triggerbotReactionMax;
    bool triggerbotHumanoids;
    int triggerbotToggle;

    bool freecam;
    float freecamSpeed;
    int freecamToggle;

    bool infjump;
    int infjumpToggle;
    bool noclip;
    int noclipToggle;

    bool gravity;
    float gravityValue;

    bool fly;
    float flySpeed;
    float flyHover;
    int flyForward;
    int flyLeft;
    int flyBackward;
    int flyRight;
    int flyUp;
    int flyDown;
    int flyToggle;

    bool walkspeed;
    float walkspeedSpeed;

    bool jumppower;
    float jumppowerValue;
    bool jumpheight;
    float jumpheightValue;
    bool usejumppower;
    bool usejumppowerValue;

    bool velocityspeed;
    float velocityspeedSpeed;
};

extern Data settings;

Data load(const std::string& path);

}

namespace features {

enum class Name { Esp, Aimbot, Triggerbot, Fly, Freecam, Infjump, Noclip };

bool available(Name name);
bool on(Name name);

struct Feature {
    bool enabled;
    int (*run)(bool);
};

int run(std::initializer_list<Feature> features);

}

namespace input {

bool key(int code);
bool button(int code);
bool pressed(int code);
bool focused();

}

namespace memory {

using uptr = uintptr_t;

bool valid(uptr addr);
bool read(uptr addr, void* out, size_t size);
bool write(uptr addr, const void* in, size_t size);
std::string readString(uptr addr, size_t limit = 256);
void setTask(task_t t);
task_t machTask();
pid_t machPid();

bool attach();
bool select(int argc, char** argv);
uptr base();
uptr allocate(size_t size);
bool deallocate(uptr addr, size_t size);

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
uptr character(uptr player);
uptr humanoid(uptr character);

}

namespace localplayer {

using uptr = uintptr_t;

struct Data {
    uptr player;
    uptr character;
    uptr humanoid;
    uptr hrp;
    uptr primitive;
    uptr cam;
};

Data get();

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
const char* part(const std::string& name, Type type);

}

namespace humanoids {

using uptr = uintptr_t;

struct Model {
    uptr inst;
    uptr humanoid;
    rig::Type type;
};

std::vector<Model> models();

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
bool unit(Vec3& v);

}

namespace basepart {

using uptr = uintptr_t;

struct Data {
    visual::Vec3 pos;
    visual::Vec3 size;
    float rotation[9];
};

bool isaBasePart(const std::string& name);
bool read(uptr part, Data& out, float maxSize = 100);
visual::Vec3 world(const Data& part, const visual::Vec3& point);
visual::Vec3 local(const Data& part, const visual::Vec3& point);
visual::Vec3 localVector(const Data& part, const visual::Vec3& vector);
void localRotation(const Data& base, const Data& part, float* out);
void worldRotation(const Data& base, const Data& part, float* out);

}

namespace instance {

using uptr = uintptr_t;

uptr parent(uptr inst);
std::string name(uptr inst);
std::string className(uptr inst);
std::vector<uptr> children(uptr inst);
uptr property(uptr inst, const std::string& name, bool* complete = nullptr);
uptr findFirstChild(const std::string& path);
uptr findFirstChild(uptr inst, const std::string& path);
uptr findFirstChildOfClass(const std::string& path);
uptr findFirstChildOfClass(uptr inst, const std::string& path);

}

namespace humanoid {

int run(bool background = false);

}

namespace walkspeed {

using uptr = uintptr_t;

float get(uptr inst);
bool set(uptr inst, float speed);

}

namespace jumppower {

float get(uintptr_t inst);
bool set(uintptr_t inst, float value);

}

namespace jumpheight {

float get(uintptr_t inst);
bool set(uintptr_t inst, float value);

}

namespace usejumppower {

bool get(uintptr_t inst);
bool set(uintptr_t inst, bool value);

}

namespace velocityspeed {

using uptr = uintptr_t;

bool set(float x, float z, float speed);
int run(bool background = false);

}

namespace esp {

using uptr = uintptr_t;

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

bool partBox(const basepart::Data& part, const visual::State& state, Rect& out);
void addBox(Rect& out, const Rect& box, bool& first);
std::vector<Frame> frames(uptr base);

}

namespace overlay {

int run(bool background = false);

}

namespace camera {

using uptr = uintptr_t;

bool aim(uptr cam, const visual::Vec3& point);

}

namespace freecam {

using uptr = uintptr_t;

void reset();
bool update(float x, float y, float z, float seconds);
int run(bool background = false);

}

namespace infjump {

int run(bool background = false);

}

namespace noclip {

int run(bool background = false);

}

namespace workspace {

int run(bool background = false);

}

namespace gravity {

float get();
bool set(float value);

}

namespace aimbot {

using uptr = uintptr_t;

bool update(uptr base, uptr& target);
int run(bool background = false);

}

namespace wallcheck {

bool visible(const visual::Vec3& origin, const visual::Vec3& target);
int run(bool background = false);

}

namespace checks {

bool alive(uintptr_t humanoid);
bool sameTeam(uintptr_t player, uintptr_t local);

}

namespace triggerbot {

uintptr_t target(uintptr_t base);
int delay();
int reactionTime();
int run(bool background = false);

}

namespace fly {

using uptr = uintptr_t;

void reset();
bool update(float x, float y, float z);
int run(bool background = false);

}
