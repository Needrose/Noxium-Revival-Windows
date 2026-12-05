#include "dm.hpp"

namespace aimbot {

// silent mode will be implemented later on because i have to use a diff method
bool silent() {
    return config::current().aimbot.mode == "Silent" || games::flingthingsandpeople::silent();
}

void silentPause() {
    if (auto* client = api::current())
        client->silentTarget = 0;
}

bool silentReset() {
    silentPause();
    return true;
}

bool silentMode(uptr base, uptr& target) {
    return false;
}

}
