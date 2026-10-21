#include "dm.hpp"

namespace services {

uptr WorkspaceService() {
    return instance::walk("game.Workspace");
}

uptr PlayerService() {
    return instance::walk("game.Players");
}

uptr ReplicatedStorageService() {
    return instance::walk("game.ReplicatedStorage");
}

uptr TeamsService() {
    return instance::walk("game.Teams");
}

}
