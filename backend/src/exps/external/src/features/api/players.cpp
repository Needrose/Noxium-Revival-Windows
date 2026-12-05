#include "dm.hpp"
#include <nlohmann/json.hpp>

namespace api {

using json = nlohmann::json;

static std::pair<int, std::string> playerList() {
    if (!ready())
        return {503, {}};

    auto* client = current();
    auto epoch = client->epoch.load();
    std::vector<PlayerInfo> players;

    for (auto player : gov::players()) {
        auto name = instance::name(player);
        auto displayName = memory::readString(player + Offsets::Player::DisplayName);
        auto id = memory::read<int64_t>(player + Offsets::Player::UserId);

        if (!name.empty() && id > 0)
            players.push_back({std::move(name), std::move(displayName), id});
    }

    loadHeadshots(client, players, epoch);

    json list = json::array();
    {
        std::lock_guard hold(client->playersLock);

        for (const auto& player : players) {
            auto found = client->headshots.find(player.id);
            std::string image = found == client->headshots.end() ? "" : found->second;

            list.push_back({
                {"username", player.name},
                {"displayName", player.displayName},
                {"userId", player.id},
                {"headshot", image}
            });
        }
    }

    try {
        return {200, list.dump()};
    } catch (const json::exception&) {
        return {500, {}};
    }
}

std::pair<int, std::string> playerRequest(const std::string& method, const std::string& path, const std::string&) {
    if (path == "players")
        return method == "GET" ? playerList() : std::pair{405, std::string{}};

    return universal::tptoplayer::request(method, path);
}

}
