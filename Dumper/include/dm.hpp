#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <mach/mach.h>
#include <chrono>
#include <stdexcept>

namespace memory {

using uptr = uintptr_t;

struct Segment {
    uptr start;
    size_t size;
    std::string name;
};

extern pid_t pid;
extern std::vector<Segment> segments;
extern uptr stringFlag;
extern uptr stringLength;

bool valid(uptr addr);
bool read(uptr addr, void* out, size_t size);
std::string readString(uptr addr);
std::string rawString(uptr addr);
void setTask(task_t t);
task_t machTask();
bool inImage(uptr addr);
void cache(bool enabled);
bool attach(pid_t wanted = 0);
uptr base();
void close();

template <typename T>
T read(uptr addr) {
    T v{};
    if (!memory::read(addr, &v, sizeof(v)))
        return {};
    return v;
}

}

namespace arch {

using uptr = uintptr_t;

bool load(uptr image);
const char* name();
std::vector<uptr> fields(const std::string& name);

}

namespace gov {

using uptr = uintptr_t;

void scan();

}

namespace instance {

using uptr = uintptr_t;

struct Layout {
    uptr nameBase = 0;
    uptr name = 0;
    uptr descriptor = 0;
    uptr className = 0;
    uptr children = 0;
};

extern Layout layout;

std::string name(uptr inst);
std::string className(uptr inst);
std::vector<uptr> children(uptr inst);
uptr findFirstChild(uptr inst, const std::string& wanted);
uptr walk(const std::string& path);
uptr walk(uptr inst, const std::string& path);
void scan();

}

namespace player {

using uptr = uintptr_t;

uptr scan();

}

namespace camera {

using uptr = uintptr_t;

void scan();

}

namespace services {

using uptr = uintptr_t;

uptr WorkspaceService();
uptr PlayerService();

}

namespace humanoid {

using uptr = uintptr_t;

void scan(uptr humanoid);

}

namespace basepart {

using uptr = uintptr_t;

void scan();

}

namespace visualengine {

using uptr = uintptr_t;

void scan();
float width();
float height();

}

namespace rtti {

using uptr = uintptr_t;

std::string name(uptr inst);
uptr complete(uptr inst);
void clear();

}

namespace dump {

using uptr = uintptr_t;

extern uptr game;
extern uptr engine;
extern uptr fake;
extern int width;
extern int height;
extern std::chrono::steady_clock::time_point started;

std::string version();
void add(const std::string& key, intptr_t value);
void save(const std::string& path);
std::vector<uptr> matches(uptr inst, const void* value, size_t size, size_t limit, size_t step = 4);
uptr one(const std::vector<uptr>& values);

}
