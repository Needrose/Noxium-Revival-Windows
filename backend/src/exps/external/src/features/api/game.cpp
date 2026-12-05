#include "dm.hpp"
#include <nlohmann/json.hpp>
#include <mutex>
#include <unordered_map>

namespace api {

using json = nlohmann::json;

static std::string gameName(uint64_t universe) {
    static std::mutex lock;
    static std::unordered_map<uint64_t, std::string> names;
    std::lock_guard hold(lock);

    auto found = names.find(universe);
    if (found != names.end())
        return found->second;

    auto response = script::http::request("GET", "https://games.roblox.com/v1/games?universeIds=" + std::to_string(universe), {}, {});
    if (!response.ok)
        return {};

    json root = json::parse(response.body, nullptr, false);
    if (!root.is_object() || !root.contains("data") || !root["data"].is_array() || root["data"].empty())
        return {};

    const auto& game = root["data"][0];
    if (!game.is_object() || !game.contains("name") || !game["name"].is_string())
        return {};

    auto value = game["name"].get<std::string>();
    if (value.empty())
        return {};

    names[universe] = value;
    return value;
}

static std::string gameIcon(uint64_t universe) {
    static std::mutex lock;
    static std::unordered_map<uint64_t, std::string> icons;
    std::lock_guard hold(lock);

    auto found = icons.find(universe);
    if (found != icons.end())
        return found->second;

    auto response = script::http::request("GET", "https://thumbnails.roblox.com/v1/games/icons?universeIds=" + std::to_string(universe) + "&size=150x150&format=Png&isCircular=false", {}, {});
    if (!response.ok)
        return {};

    json root = json::parse(response.body, nullptr, false);
    if (!root.is_object() || !root.contains("data") || !root["data"].is_array() || root["data"].empty())
        return {};

    const auto& item = root["data"][0];
    if (!item.is_object() || !item.contains("imageUrl") || !item["imageUrl"].is_string())
        return {};

    auto value = item["imageUrl"].get<std::string>();
    if (value.empty())
        return {};

    icons[universe] = value;
    return value;
}

std::pair<int, std::string> gameRequest(const std::string& method, const std::string& path) {
    if (method != "GET")
        return {405, {}};
    if (path != "game" || !ready())
        return {503, {}};

    auto game = current()->game.load();
    auto place = datamodel::placeId(game);
    auto universe = datamodel::gameId(game);
    if (!place || !universe)
        return {503, {}};

    auto name = gameName(universe);
    auto icon = gameIcon(universe);
    json info = {
        {"placeId", place},
        {"universeId", universe},
        {"name", name},
        {"icon", icon}
    };

    try {
        return {200, info.dump()};
    } catch (const json::exception&) {
        return {500, {}};
    }
}

}
