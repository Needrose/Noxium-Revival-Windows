#include "dm.hpp"
#include <nlohmann/json.hpp>
#include <charconv>

namespace api {

using json = nlohmann::json;

static constexpr size_t pageSize = 200;

static json item(uintptr_t inst, const std::string& path) {
    return {
        {"name", instance::name(inst)},
        {"class", instance::className(inst)},
        {"path", path}
    };
}

std::pair<int, std::string> instanceRequest(const std::string& method, const std::string& path) {
    if (method != "GET")
        return {405, {}};
    if (!ready())
        return {503, {}};

    auto* client = current();
    auto epoch = client->epoch.load();
    auto game = client->game.load();
    auto inst = game;
    auto route = std::string("/instances");
    size_t offset = 0;

    if (path != "instances") {
        auto pos = sizeof("instances/") - 1;
        while (pos < path.size()) {
            auto end = path.find('/', pos);
            auto last = end == std::string::npos ? path.size() : end;
            auto first = path.data() + pos;
            auto finish = path.data() + last;
            size_t index = 0;

            if (first != finish && *first == '@') {
                ++first;
                auto result = std::from_chars(first, finish, index);
                if (first == finish || result.ec != std::errc{} || result.ptr != finish || end != std::string::npos)
                    return {404, {}};
                offset = index;
                break;
            }

            auto result = std::from_chars(first, finish, index);
            if (first == finish || result.ec != std::errc{} || result.ptr != finish)
                return {404, {}};

            auto child = instance::children(inst, index, 1);
            if (child.empty())
                return {404, {}};

            inst = child.front();
            route += "/" + std::to_string(index);
            pos = last + 1;
            if (end != std::string::npos && pos == path.size())
                return {404, {}};
        }
    }

    if (!memory::valid(inst))
        return {404, {}};

    bool more = false;
    auto children = instance::children(inst, offset, pageSize, &more);
    json list = json::array();

    for (size_t i = 0; i < children.size(); ++i) {
        auto child = route + "/" + std::to_string(offset + i);
        list.push_back(item(children[i], child));
    }

    if (client->epoch.load() != epoch || client->game.load() != game)
        return {503, {}};

    json object = {
        {"name", instance::name(inst)},
        {"class", instance::className(inst)},
        {"path", route},
        {"offset", offset},
        {"children", std::move(list)}
    };
    if (more)
        object["next"] = route + "/@" + std::to_string(offset + children.size());

    try {
        return {200, object.dump()};
    } catch (const json::exception&) {
        return {500, {}};
    }
}

}
