#include "dm.hpp"

namespace services {

uptr WorkspaceService() {
    return instance::findFirstChildOfClass("game.Workspace");
}

uptr PlayerService() {
    return instance::findFirstChildOfClass("game.Players");
}

uptr ReplicatedStorageService() {
    return instance::findFirstChildOfClass("game.ReplicatedStorage");
}

uptr TeamsService() {
    return instance::findFirstChildOfClass("game.Teams");
}

}
