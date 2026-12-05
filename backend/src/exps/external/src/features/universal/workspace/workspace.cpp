#include "dm.hpp"

namespace workspace {

uintptr_t lighting() {
    auto game = gov::game(memory::base());
    auto* client = api::current();

    if (!client || game != client->game.load())
        return 0;

    auto model = datamodel::base(game);
    if (!memory::valid(model))
        return 0;

    uint64_t place = 0;
    if (!memory::read(model + Offsets::DataModel::PlaceId, &place, sizeof(place)) || !place)
        return 0;

    return services::LightingService();
}

int run(bool) {
    gravity::run();
    return 0;
}

}
