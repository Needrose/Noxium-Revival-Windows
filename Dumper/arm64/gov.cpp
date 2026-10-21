#include "dm.hpp"
#include <cstring>
#include <map>
#include <algorithm>

namespace gov {

static std::vector<instance::Layout> layouts(uptr game) {
    std::vector<instance::Layout> out;
    for (uptr descOff = 0x10; descOff < 0x100; descOff += 8) {
        dump::check();
        auto desc = memory::read<uptr>(game + descOff);
        if (!memory::valid(desc))
            continue;
        for (uptr classOff = 0; classOff < 0x40; classOff += 8) {
            if (memory::rawString(memory::read<uptr>(desc + classOff)) != "DataModel")
                continue;
            for (uptr nameBase = 0x20; nameBase < 0x140; nameBase += 8) {
                auto ptr = memory::read<uptr>(game + nameBase);
                if (!memory::valid(ptr))
                    continue;
                for (uptr nameOff = 0; nameOff < 0x30; nameOff += 8) {
                    auto name = memory::rawString(ptr + nameOff);
                    if (name == "Ugc" || name == "Game")
                        out.push_back({nameBase, nameOff, descOff, classOff, 0});
                }
            }
        }
    }
    return out;
}

void scan() {
    memory::cache(true);
    std::vector<std::pair<uptr, uptr>> models;
    std::vector<std::pair<uptr, uptr>> engines;
    for (const auto& seg : memory::segments) {
        if (seg.name.rfind("__DATA", 0) != 0)
            continue;
        for (size_t at = 0; at < seg.size; at += 0x10000) {
            dump::check();
            std::vector<uint8_t> bytes(std::min<size_t>(0x10000, seg.size - at));
            if (!memory::read(seg.start + at, bytes.data(), bytes.size()))
                continue;
            for (size_t i = 0; i + 8 <= bytes.size(); i += 8) {
                uptr object;
                std::memcpy(&object, bytes.data() + i, 8);
                if (!memory::valid(object))
                    continue;
                auto type = rtti::name(object);
                auto slot = seg.start + at + i - memory::base();
                if (type == "RBX::DataModel")
                    models.emplace_back(slot, object);
                else if (type == "RBX::Graphics::VisualEngine")
                    engines.emplace_back(slot, object);
            }
        }
    }

    struct Chain {
        uptr slot;
        uptr fake;
        uptr game;
        intptr_t offset;
        instance::Layout layout;
    };
    std::vector<Chain> chains;
    std::map<uptr, std::vector<std::pair<uptr, instance::Layout>>> objects;
    for (auto [slot, object] : models) {
        dump::check();
        auto top = rtti::complete(object);

        if (!top || top == object)
            continue;
        if (!objects.count(top)) {
            auto& found = objects[top];
            for (uptr sub = 0; sub < 0x600; sub += 8) {
                uptr inst = top + sub;

                if (memory::read<uptr>(inst + 8) != inst)
                    continue;
                for (auto layout : layouts(inst))
                    found.emplace_back(inst, layout);
            }
        }

        for (auto [inst, layout] : objects[top]) {
            for (intptr_t off = -0x400; off <= 0x400; off += 8) {
                if (memory::read<uptr>(object + off) == inst)
                    chains.push_back({slot, object, inst, off, layout});
            }
        }
    }

    if (chains.size() != 1) {
        throw std::runtime_error("couldn't find");
    }

    auto chain = chains.front();
    dump::game = chain.game;
    dump::fake = chain.fake;
    instance::layout = chain.layout;
    dump::add("FakeDataModel::Pointer", chain.slot);
    dump::add("FakeDataModel::RealDataModel", chain.offset);

    if (engines.size() != 1)
        throw std::runtime_error("couldn't find");

    dump::engine = engines.front().second;
    dump::add("VisualEngine::Pointer", engines.front().first);
    memory::cache(false);
}

}
