#include "dm.hpp"
#import <Foundation/Foundation.h>
#include <charconv>
#include <cmath>
#include <limits>

namespace config {

static id object(const Data& data) {
    return (__bridge id)data.root.get();
}

static Data keep(id root) {
    Data data;
    data.root = std::shared_ptr<const void>(CFBridgingRetain(root), CFRelease);
    data.read();
    return data;
}

static id value(const Data& data, const char* group, const char* key) {
    @autoreleasepool {
        return object(data)[[NSString stringWithUTF8String:group]][[NSString stringWithUTF8String:key]];
    }
}

bool Data::boolean(const char* group, const char* key) const {
    return [value(*this, group, key) boolValue];
}

int Data::integer(const char* group, const char* key) const {
    return [value(*this, group, key) intValue];
}

float Data::number(const char* group, const char* key) const {
    return [value(*this, group, key) floatValue];
}

std::string Data::text(const char* group, const char* key) const {
    @autoreleasepool {
        return [value(*this, group, key) UTF8String] ?: "";
    }
}

static bool rangeValue(const std::string& text, Range& out) {
    auto dash = text.find('-');
    if (dash == std::string::npos) return false;
    auto a = std::from_chars(text.data(), text.data() + dash, out.min);
    auto b = std::from_chars(text.data() + dash + 1, text.data() + text.size(), out.max);
    return a.ec == std::errc{} && b.ec == std::errc{} && a.ptr == text.data() + dash &&
        b.ptr == text.data() + text.size() && out.min >= 0 && out.min <= out.max;
}

Range Data::range(const char* group, const char* field) const {
    Range out;
    rangeValue(text(group, field), out);
    return out;
}

void Data::read() {
    esp.enabled = boolean("esp", "enabled");
    esp.toggle = integer("esp", "toggle");
    esp.stabilizer = boolean("esp", "stabilizer");
    esp.smoothing = boolean("esp", "smoothing");
    esp.allowLocalplayer = boolean("esp", "allow_localplayer");
    esp.allowLocalplayerTeam = boolean("esp", "allow_localplayer_team");
    esp.humanoids = boolean("esp", "humanoids");

    aimbot.enabled = boolean("aimbot", "enabled");
    aimbot.toggle = integer("aimbot", "toggle");
    aimbot.trigger = integer("aimbot", "trigger");
    aimbot.mode = text("aimbot", "mode");
    aimbot.part = text("aimbot", "part");
    aimbot.teamcheck = boolean("aimbot", "teamcheck");
    aimbot.alivecheck = boolean("aimbot", "alivecheck");
    aimbot.humanoids = boolean("aimbot", "humanoids");

    fovcircle.enabled = boolean("fovcircle", "enabled");
    fovcircle.radius = number("fovcircle", "radius");
    fovcircle.thickness = number("fovcircle", "thickness");

    triggerbot.enabled = boolean("triggerbot", "enabled");
    triggerbot.toggle = integer("triggerbot", "toggle");
    triggerbot.teamcheck = boolean("triggerbot", "teamcheck");
    triggerbot.alivecheck = boolean("triggerbot", "alivecheck");
    triggerbot.delay = integer("triggerbot", "delay");
    triggerbot.randomizedDelay = range("triggerbot", "randomized_delay_range");
    triggerbot.randomizedDelay.enabled = boolean("triggerbot", "randomized_delay");
    triggerbot.randomizedReactionTime = range("triggerbot", "randomized_reaction_time_range");
    triggerbot.randomizedReactionTime.enabled = boolean("triggerbot", "randomized_reaction_time");
    triggerbot.humanoids = boolean("triggerbot", "humanoids");

    fly.enabled = boolean("fly", "enabled");
    fly.toggle = integer("fly", "toggle");
    fly.speed = number("fly", "speed");
    fly.hover = number("fly", "hover");
    fly.forward = integer("fly", "forward");
    fly.left = integer("fly", "left");
    fly.back = integer("fly", "back");
    fly.right = integer("fly", "right");
    fly.up = integer("fly", "up");
    fly.down = integer("fly", "down");

    walkspeed.enabled = boolean("walkspeed", "enabled");
    walkspeed.speed = number("walkspeed", "speed");

    jumppower.enabled = boolean("jumppower", "enabled");
    jumppower.value = number("jumppower", "value");

    jumpheight.enabled = boolean("jumpheight", "enabled");
    jumpheight.value = number("jumpheight", "value");

    usejumppower.enabled = boolean("usejumppower", "enabled");
    usejumppower.value = boolean("usejumppower", "value");

    velocityspeed.enabled = boolean("velocityspeed", "enabled");
    velocityspeed.speed = number("velocityspeed", "speed");

    freecam.enabled = boolean("freecam", "enabled");
    freecam.toggle = integer("freecam", "toggle");
    freecam.speed = number("freecam", "speed");

    infjump.enabled = boolean("infjump", "enabled");
    infjump.toggle = integer("infjump", "toggle");

    gravity.enabled = boolean("gravity", "enabled");
    gravity.value = number("gravity", "value");

    noclip.enabled = boolean("noclip", "enabled");
    noclip.toggle = integer("noclip", "toggle");
}

static bool boolean(id value) {
    return [value isKindOfClass:[NSNumber class]] && CFGetTypeID((__bridge CFTypeRef)value) == CFBooleanGetTypeID();
}

std::vector<std::pair<std::string, int>> Data::toggles() const {
    @autoreleasepool {
        std::vector<std::pair<std::string, int>> out;

        for (NSString* name in object(*this)) {
            id code = object(*this)[name][@"toggle"];

            if ([code isKindOfClass:[NSNumber class]] && !config::boolean(code))
                out.emplace_back(name.UTF8String, [code intValue]);
        }

        return out;
    }
}

Data parse(const std::string& text) {
    @autoreleasepool {
        NSData* bytes = [NSData dataWithBytes:text.data() length:text.size()];
        id root = [NSJSONSerialization JSONObjectWithData:bytes options:NSJSONReadingJSON5Allowed error:nil];
        if (![root isKindOfClass:[NSDictionary class]])
            return {};
        for (id group in root) {
            id section = root[group];
            if (![section isKindOfClass:[NSDictionary class]])
                return {};
            for (id key in section) {
                id item = section[key];
                if (![item isKindOfClass:[NSString class]] && ![item isKindOfClass:[NSNumber class]])
                    return {};
                if ([item isKindOfClass:[NSNumber class]] && !std::isfinite([item doubleValue]))
                    return {};
            }
        }
        return keep(root);
    }
}

bool readSettings(const Data& data, const std::string& group, std::string& json) {
    @autoreleasepool {
        id section = object(data)[[NSString stringWithUTF8String:group.c_str()]];
        if (!section) return false;
        NSData* bytes = [NSJSONSerialization dataWithJSONObject:section options:0 error:nil];
        if (!bytes) return false;
        json.assign(static_cast<const char*>(bytes.bytes), bytes.length);
        return true;
    }
}

bool updateSettings(Data& data, const std::string& group, const std::string& json) {
    @autoreleasepool {
        NSString* name = [NSString stringWithUTF8String:group.c_str()];
        NSDictionary* old = object(data)[name];
        if (!old)
            return false;

        NSData* bytes = [NSData dataWithBytes:json.data() length:json.size()];
        id patch = [NSJSONSerialization JSONObjectWithData:bytes options:0 error:nil];
        if (![patch isKindOfClass:[NSDictionary class]])
            return false;

        NSMutableDictionary* section = [old mutableCopy];
        for (NSString* key in patch) {
            id before = old[key], after = patch[key];
            bool valid = false;
            if (boolean(before)) {
                valid = boolean(after);
            } else if ([before isKindOfClass:[NSNumber class]]) {
                valid = [after isKindOfClass:[NSNumber class]] && !boolean(after);
                double n = valid ? [after doubleValue] : 0;
                valid = valid && std::isfinite(n);
                if (CFNumberIsFloatType((__bridge CFNumberRef)before)) {
                    valid = valid && std::abs(n) <= std::numeric_limits<float>::max();
                    after = @(n);
                } else {
                    valid = valid && n == std::trunc(n) && n >= std::numeric_limits<int>::min() && n <= std::numeric_limits<int>::max();
                    if (valid) after = @(static_cast<int>(n));
                }
            } else if ([before isKindOfClass:[NSString class]]) {
                valid = [after isKindOfClass:[NSString class]];
                if (valid && group == "aimbot" && [key isEqualToString:@"mode"])
                    valid = [after isEqualToString:@"Camera"] || [after isEqualToString:@"Mouse"];
                Range bounds;
                if (valid && rangeValue([before UTF8String], bounds))
                    valid = rangeValue([after UTF8String], bounds);
            }
            if (!valid)
                return false;

            section[key] = after;
        }
        NSMutableDictionary* root = [object(data) mutableCopy];
        root[name] = [section copy];
        data = keep([root copy]);
        return true;
    }
}

State::State(const Data& defaults) : initial(defaults), values(defaults) {}

Data State::current() const {
    std::lock_guard hold(lock);
    return values;
}

Data State::defaults() const {
    return initial;
}

bool State::update(const std::string& group, const std::string& json) {
    std::lock_guard hold(lock);
    return updateSettings(values, group, json);
}

bool State::toggle(const std::string& group) {
    std::lock_guard hold(lock);
    bool enabled = values.boolean(group.c_str(), "enabled");
    auto json = enabled ? R"({"enabled":false})" : R"({"enabled":true})";

    return updateSettings(values, group, json);
}

}
