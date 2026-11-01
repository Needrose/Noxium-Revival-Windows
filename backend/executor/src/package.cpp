#include "dm.hpp"
#include <Luau/Compiler.h>
#include <Luau/BytecodeBuilder.h>
#include <Luau/BytecodeUtils.h>
#include "signer/include/signer.h"
#define XXH_INLINE_ALL
#include "signer/xxhash/xxhash.h"
#include <zstd.h>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>

namespace script {

class Encoder : public Luau::BytecodeEncoder {
    void encode(uint32_t* data, size_t count) override {
        for (size_t i = 0; i < count;) {
            auto& opcode = *reinterpret_cast<uint8_t*>(data + i);
            i += Luau::getOpLength(LuauOpcode(opcode));
            opcode *= 227;
        }
    }
};

static std::string compile(const std::string& text) {
    static Encoder encoder;
    Luau::CompileOptions options;
    options.vectorLib = "Vector3";
    options.vectorCtor = "new";
    options.vectorType = "Vector3";
    return Luau::compile(text, options, {}, &encoder);
}

static std::vector<uint8_t> compress(const std::vector<uint8_t>& bc) {
    auto max = ZSTD_compressBound(bc.size());
    std::vector<uint8_t> out(max + 8);
    uint32_t size = bc.size();

    memcpy(out.data(), "RSB1", 4);
    memcpy(out.data() + 4, &size, sizeof(size));

    auto n = ZSTD_compress(out.data() + 8, max, bc.data(), bc.size(), ZSTD_maxCLevel());
    if (ZSTD_isError(n))
        return {};
    out.resize(n + 8);

    uint32_t key = XXH32(out.data(), out.size(), 42);
    auto k = reinterpret_cast<uint8_t*>(&key);
    for (size_t i = 0; i < out.size(); i++)
        out[i] ^= k[i % 4] + static_cast<uint8_t>(i * 41);
    return out;
}

static std::vector<uint8_t> read(const char* path) {
    std::ifstream in(path, std::ios::binary);
    if (!in)
        return {};

    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

std::vector<uint8_t> package(const std::string& path) {
    if (path.size() <= 5 || path.compare(path.size() - 5, 5, ".luau") != 0)
        return read(path.c_str());

    std::ifstream file(path);
    if (!file)
        return {};

    std::string text{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    if (text.empty())
        return {};

    text += "\nreturn setmetatable({}, { __index = function() return function() end end })";

    auto bc = compile(text);
    if (bc.empty() || bc[0] == '\0') {
        std::cerr << (bc.empty() ? "compile failed" : bc.c_str() + 1) << '\n';
        return {};
    }
    if (bc.size() < 1024)
        bc.resize(1024);

    signing::signer signer;
    auto out = signer.sign({reinterpret_cast<const uint8_t*>(bc.data()), bc.size()});
    if (!signer.verify(out))
        return {};

    return compress(out);
}

}
