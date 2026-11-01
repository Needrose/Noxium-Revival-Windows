#include "dm.hpp"
#include <ApplicationServices/ApplicationServices.h>
#include <unistd.h>

constexpr const char* bridge = SCRIPTS "/bridge.luau";
constexpr const char* file = SCRIPTS "/script.luau";

static script::uptr yeen(const script::Data& data) {
    return instance::findFirstChild(data.game, "CoreGui.RobloxGui.YEEN");
}

static void escape() {
    auto down = CGEventCreateKeyboardEvent(nullptr, 0x35, true);
    auto up = CGEventCreateKeyboardEvent(nullptr, 0x35, false);
    CGEventPostToPid(memory::machPid(), down);
    usleep(40000);
    CGEventPostToPid(memory::machPid(), up);
    CFRelease(down);
    CFRelease(up);
}

static bool install() {
    auto buf = script::package(bridge);
    script::Data data{};
    script::Saved saved{};
    if (buf.empty() || !script::open(data) || !script::swap(data, script::donor(data), buf, saved))
        return false;

    script::uptr v = 0;
    for (int i = 0; i < 1500 && !memory::valid(v); i++) {
        if (i % 5 == 0)
            escape();
        v = yeen(data);
        usleep(100000);
    }
    script::rst(saved);
    return memory::valid(v);
}

int main() {
    auto buf = script::package(file);
    script::Data data{};
    if (buf.empty() || !script::open(data))
        return 1;

    auto v = yeen(data);
    if (!memory::valid(v) && (!install() || !script::open(data)))
        return 1;

    v = yeen(data);
    script::Saved saved{};
    if (!script::swap(data, script::donor(data), buf, saved))
        return 1;

    auto n = memory::read<int32_t>(v + Offsets::IntValue::Value);
    memory::write<int32_t>(v + Offsets::IntValue::Value, n + 1);
    usleep(400000);
    script::rst(saved);
    return 0;
}
