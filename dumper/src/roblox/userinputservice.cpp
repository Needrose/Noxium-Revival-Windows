#include "dm.hpp"

namespace userinputservice {

void scan() {
    auto players = services::PlayerService();
    auto player = memory::read<uptr>(players + dump::get("Player::LocalPlayer"));
    auto box = instance::walk(player, "PlayerGui.Enabled.TextBox");
    auto input = instance::walk("game.UserInputService");
    if (instance::className(box) != "TextBox")
        dump::couldntFind();

    for (uptr off = 0x200; off < 0x400; ++off) {
        auto state = memory::read<uptr>(input + off);
        if (!memory::valid(state))
            continue;

        for (uptr at = 0x20; at < 0x50; ++at) {
            if (memory::read<uptr>(state + at) != box)
                continue;

            dump::add("UserInputService::WindowInputState", off);
            dump::add("WindowInputState::CurrentTextBox", at);
            return;
        }
    }

    dump::couldntFind();
}

}
