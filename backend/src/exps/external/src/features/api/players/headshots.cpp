#include "dm.hpp"
#include <nlohmann/json.hpp>
#include <algorithm>

namespace api {

using json = nlohmann::json;

void loadHeadshots(Client* client, const std::vector<PlayerInfo>& players, uint64_t epoch) {
    std::vector<int64_t> missing;

    {
        std::lock_guard hold(client->playersLock);

        for (const auto& player : players) {
            if (player.id > 0 && !client->headshots.contains(player.id))
                missing.push_back(player.id);
        }
    }

    for (size_t start = 0; start < missing.size(); start += 100) {
        std::string ids;

        for (size_t i = start; i < std::min(start + 100, missing.size()); ++i) {
            if (!ids.empty())
                ids += ',';

            ids += std::to_string(missing[i]);
        }

        auto url = "https://thumbnails.roblox.com/v1/users/avatar-headshot?userIds=" + ids + "&size=48x48&format=Png&isCircular=false";
        auto response = script::http::request("GET", url, {}, {});

        if (!response.ok)
            continue;

        json root = json::parse(response.body, nullptr, false);
        if (!root.is_object() || !root.contains("data") || !root["data"].is_array() || client->epoch != epoch)
            continue;

        std::lock_guard hold(client->playersLock);

        for (const auto& item : root["data"]) {
            if (item.is_object() && item.contains("targetId") && item["targetId"].is_number_integer() &&
                item.contains("imageUrl") && item["imageUrl"].is_string()) {
                client->headshots[item["targetId"].get<int64_t>()] = item["imageUrl"].get<std::string>();
            }
        }
    }
}

}
