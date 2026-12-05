#include "dm.hpp"
#include <map>
#include <mutex>

namespace datamodel {

static std::mutex lock;
static std::map<uptr, uptr> bases;

// temp method because i couldnt figure out how to get DataModel::InstanceOffset
uptr base(uptr game) {
    if (!memory::valid(game) || gov::game(memory::base()) != game)
        return 0;

    {
        std::lock_guard hold(lock);
        auto found = bases.find(game);
        if (found != bases.end())
            return found->second;
    }

    uptr out = 0;
    for (uptr at = game; game - at <= 0x1000; at -= sizeof(uptr)) {
        if (instance::className(at) == "DataModel") {
            out = at;
            break;
        }

        if (at < sizeof(uptr))
            break;
    }

    std::lock_guard hold(lock);
    if (bases.size() > 16)
        bases.clear();
    bases[game] = out;
    return out;
}

uint64_t gameId(uptr game) {
    auto model = base(game);
    if (!memory::valid(model))
        return 0;

    uint64_t id = 0;
    if (!memory::read(model + Offsets::DataModel::GameId, &id, sizeof(id)))
        return 0;

    return id;
}

uint64_t placeId(uptr game) {
    auto model = base(game);
    if (!memory::valid(model))
        return 0;

    uint64_t id = 0;
    if (!memory::read(model + Offsets::DataModel::PlaceId, &id, sizeof(id)))
        return 0;

    return id;
}

}
