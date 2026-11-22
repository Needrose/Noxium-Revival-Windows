#include "dm.hpp"
#include <charconv>
#include <regex>

namespace datamodel {

using uptr = uintptr_t;

static std::string fixture(uptr workspace, const std::string& name) {
    auto folder = instance::findFirstChild(workspace, name);
    auto children = instance::children(folder);
    return instance::name(dump::one(children));
}

static int number(const std::string& text) {
    int value = 0;
    auto result = std::from_chars(text.data(), text.data() + text.size(), value);
    if (result.ec != std::errc{} || result.ptr != text.data() + text.size() || value < 0)
        dump::couldntFind();
    return value;
}

static uptr field(const std::string& name, uptr base) {
    auto off = dump::one(arch::fields(name, "DataModel", dump::game));
    if (dump::game < base || off > 0x1000 || dump::game - base > 0x1000 - off)
        dump::couldntFind();
    return dump::game - base + off;
}

static void view() {
    std::vector<std::array<uptr, 3>> found;
    uptr target = 0;

    for (uptr i = 0x100; i < 0x250; i += sizeof(uptr)) {
        auto first = memory::read<uptr>(dump::game + i);
        if (!memory::valid(first))
            continue;

        for (uptr j = 0; j < 0x50; j += sizeof(uptr)) {
            auto second = memory::read<uptr>(first + j);
            if (!memory::valid(second))
                continue;

            for (uptr k = 0; k < 0x50; k += sizeof(uptr)) {
                auto third = memory::read<uptr>(second + k);
                if (rtti::name(third) == "RBX::Graphics::RenderView") {
                    if (target && target != third)
                        dump::couldntFind();
                    target = third;
                    found.push_back({i, j, k});
                }
            }
        }
    }

    if (found.empty())
        dump::couldntFind();

    dump::add("DataModel::ToRenderView1", found[0][0]);
    dump::add("DataModel::ToRenderView2", found[0][1]);
    dump::add("DataModel::ToRenderView3", found[0][2]);
}

static void server(uptr base) {
    const std::regex pattern(R"(^((25[0-5]|2[0-4]\d|1\d\d|\d\d|\d)\.){3}(25[0-5]|2[0-4]\d|1\d\d|\d\d|\d)\|(\d{1,5})$)");
    std::vector<uptr> found;

    for (uptr off = 0; off < 0x1000; off += sizeof(uptr)) {
        if (std::regex_match(memory::readString(base + off), pattern))
            found.push_back(off);
    }

    dump::add("DataModel::ServerIP", dump::one(found));
}

void scan() {
    auto base = rtti::complete(dump::game);
    if (!memory::valid(base) || base > dump::game || dump::game - base > 0x1000)
        dump::couldntFind();

    auto workspace = services::WorkspaceService();
    auto job = fixture(workspace, "GetAJob");
    auto version = number(fixture(workspace, "PlaceVersion"));
    auto count = number(fixture(workspace, "AllPrimCount"));

    dump::add("DataModel::InstanceOffset", dump::game - base);
    dump::add("DataModel::PlaceId", field("PlaceId", base));
    dump::add("DataModel::GameId", field("GameId", base));
    dump::add("DataModel::CreatorId", field("CreatorId", base));

    auto loaded = arch::loaded(base);
    if (!loaded)
        dump::couldntFind();
    dump::add("DataModel::GameLoaded", *loaded);

    auto place = field("PlaceVersion", base);
    if (memory::read<int>(base + place) != version)
        dump::couldntFind();
    dump::add("DataModel::PlaceVersion", place);

    dump::add("DataModel::JobId", dump::string(base, job));
    dump::add("DataModel::Workspace", dump::pointer(base, workspace));
    dump::add("DataModel::PrimitiveCount", dump::number(base, count));
    server(base);
    view();
}

}
