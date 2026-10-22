#include "dm.hpp"
#include <array>
#include <cmath>
#include <algorithm>

namespace basepart {

static bool near(float a, float b, float tolerance = 0.002f) {
    return std::isfinite(a) && std::abs(a - b) <= tolerance;
}

static std::vector<uptr> vectorFields(uptr object, std::array<float, 3> value) {
    std::vector<uptr> out;

    for (uptr off = 0; off + sizeof(value) <= 0x800; off += 4) {
        std::array<float, 3> got;
        if (!memory::read(object + off, got.data(), sizeof(got)))
            continue;
        if (near(got[0], value[0]) && near(got[1], value[1]) && near(got[2], value[2]))
            out.push_back(off);
    }

    return out;
}

void scan() {
    auto workspace = services::WorkspaceService();
    auto pos = instance::findFirstChild(workspace, "Position");
    auto size = instance::findFirstChild(workspace, "Size");
    auto rotation = instance::findFirstChild(workspace, "Rotation");
    auto velocity = instance::findFirstChild(workspace, "Velocity");
    auto transparent = instance::findFirstChild(workspace, "67");

    struct Pair {
        uptr field;
        uptr pos;
        uptr size;
    };

    std::vector<Pair> found;
    memory::cache(true);

    for (uptr off = 0x80; off < 0x400; off += 8) {
        auto a = memory::read<uptr>(pos + off);
        auto b = memory::read<uptr>(size + off);

        if (!memory::valid(a) || !memory::valid(b) || a == b)
            continue;

        auto positions = vectorFields(a, {255.0f, 84.7f, -255.0f});
        if (positions.empty())
            continue;

        auto sizes = vectorFields(b, {77.1f, 4.2f, 99.0f});
        for (auto p : positions) {
            for (auto s : sizes)
                found.push_back({off, p, s});
        }
    }
    memory::cache(false);

    if (found.size() > 1) {
        auto first = found.front();
        auto live = first;
        bool same = true;
        for (auto pair : found) {
            if (pair.field != first.field || pair.size != first.size)
                same = false;
            if (pair.pos < live.pos)
                live = pair;
        }
        if (same)
            found = {live};
    }
    if (found.size() != 1) {
        throw std::runtime_error("couldn't find");
    }

    auto result = found.front();
    dump::add("BasePart::Primitive", result.field);
    dump::add("Primitive::Position", result.pos);
    dump::add("Primitive::Size", result.size);

    auto posPrim = memory::read<uptr>(pos + result.field);
    auto sizePrim = memory::read<uptr>(size + result.field);
    auto rotationPrim = memory::read<uptr>(rotation + result.field);
    auto transparentPrim = memory::read<uptr>(transparent + result.field);
    uptr flags = 0;
    uint8_t anchored = 0;
    uint8_t collide = 0;

    for (uptr off = 0x100; off < 0x800; ++off) {
        auto a = memory::read<uint8_t>(posPrim + off);
        auto b = memory::read<uint8_t>(sizePrim + off);
        auto c = memory::read<uint8_t>(rotationPrim + off);
        auto d = memory::read<uint8_t>(transparentPrim + off);

        for (uint8_t mask = 1; mask; mask <<= 1) {
            if ((a & mask) && (b & mask) && (c & mask) && !(d & mask))
                anchored = mask;
            if ((a & mask) && !(b & mask) && (c & mask) && (d & mask))
                collide = mask;
        }

        if (anchored && collide) {
            flags = off;
            break;
        }

        anchored = 0;
        collide = 0;
    }

    if (!flags)
        throw std::runtime_error("couldn't find");

    dump::add("Primitive::Flags", flags);
    dump::add("PrimitiveFlags::Anchored", anchored);
    dump::add("PrimitiveFlags::CanCollide", collide);

    auto prim = memory::read<uptr>(rotation + result.field);
    std::vector<uptr> rotations;
    for (uptr off = 0; off + 36 <= 0x800; off += 4) {
        if (off + 36 != result.pos)
            continue;
        float m[9];
        if (!memory::read(prim + off, m, sizeof(m)))
            continue;

        bool valid = true;
        for (int row = 0; row < 3; ++row) {
            float norm = 0;
            for (int col = 0; col < 3; ++col)
                norm += m[row * 3 + col] * m[row * 3 + col];
            valid &= near(norm, 1, 0.001f);
        }
        if (!valid)
            continue;

        constexpr float degrees = 57.295779513f;
        float x = std::atan2(-m[7], m[8]) * degrees;
        float y = std::asin(std::clamp(m[6], -1.0f, 1.0f)) * degrees;
        float z = std::atan2(-m[3], m[0]) * degrees;
        if (near(x, -78.81f, 0.1f) && near(y, 16.93f, 0.1f) && near(z, 21.32f, 0.1f))
            rotations.push_back(off);
    }

    dump::add("Primitive::Rotation", dump::one(rotations));
    dump::add("Primitive::CFrame", dump::one(rotations));

    prim = memory::read<uptr>(velocity + result.field);
    std::vector<uptr> velocities;

    for (auto off : vectorFields(prim, {100.0f, 59.2f, 2.0f})) {
        if (off == result.pos + 12)
            velocities.push_back(off);
    }

    dump::add("Primitive::AssemblyLinearVelocity", dump::one(velocities));

    float a = 0.231f;
    float b = 0.749f;
    std::vector<uptr> transparency;

    for (auto off : dump::matches(transparent, &a, sizeof(a), 0x800)) {
        if (near(memory::read<float>(pos + off), b))
            transparency.push_back(off);
    }

    auto trans = dump::one(transparency);
    dump::add("BasePart::ReadableTransparency", trans);

    uptr local = 0;
    for (auto off : arch::fields("LocalTransparencyModifier")) {
        if (off >= trans)
            continue;
        float first = memory::read<float>(transparent + off);
        float second = memory::read<float>(pos + off);

        bool valid = std::isfinite(first) && std::isfinite(second);
        valid &= first >= 0 && first <= 1;
        valid &= second >= 0 && second <= 1;
        if (valid && off > local)
            local = off;
    }

    if (!local)
        throw std::runtime_error("couldn't find");
    dump::add("BasePart::LocalTransparencyModifier", local);
}

}
