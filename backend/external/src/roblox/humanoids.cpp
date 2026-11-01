#include "dm.hpp"
#include <chrono>
#include <mutex>
#include <algorithm>
#include <thread>
#include <unordered_set>

// we use this to find npcs in the game which 98% of npcs have humanoids in them

namespace humanoids {

static std::vector<Model> saved;
static std::mutex lock;

static std::unordered_set<uptr> playerModels() {
    std::unordered_set<uptr> out;
    for (auto player : gov::players())
        out.insert(gov::character(player));
    return out;
}

static void scan() {
    while (true) {
        std::vector<Model> found;
        std::vector<uptr> pending{services::WorkspaceService()};
        std::unordered_set<uptr> seen;
        auto players = playerModels();
        size_t count = 0;

        while (!pending.empty()) {
            auto inst = pending.back();
            pending.pop_back();
            if (!memory::valid(inst) || !seen.insert(inst).second)
                continue;

            auto children = instance::children(inst);
            if (!players.count(inst) && instance::className(inst) == "Model") { // character model
                uptr humanoid = 0;
                for (auto child : children) {
                    if (instance::className(child) == "Humanoid") {
                        humanoid = child;
                        break;
                    }
                }
                auto type = rig::type(humanoid);
                if (type != rig::Type::Unknown)
                    found.push_back({inst, humanoid, type});
            }

            pending.insert(pending.end(), children.begin(), children.end());

            if (++count % 32 == 0) {
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        }

        players = playerModels();
        std::erase_if(found, [&](const Model& model) { return players.count(model.inst); });

        {
            std::lock_guard<std::mutex> guard(lock);
            saved = std::move(found);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1500));
    }
}

std::vector<Model> models() {
    static std::once_flag once;
    std::call_once(once, [] { std::thread(scan).detach(); });

    std::lock_guard<std::mutex> guard(lock);
    return saved;
}

}
