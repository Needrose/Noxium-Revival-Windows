#include <iostream>
#include "dm.hpp"

auto walkspeedValue = 167.6f; // example value

int main(int argc, char* argv[]) {

    if (argc == 2 && std::string(argv[1]) == "--esp")
        return overlay::run();
    if (argc == 2 && std::string(argv[1]) == "--aimbot")
        return aimbot::run();
    if (argc == 2 && std::string(argv[1]) == "--fly")
        return fly::run();

    memory::attach();

    auto base = memory::base();
    auto game = gov::game(base);
    auto lpCharacter = gov::localPlayerCharacter();
    auto lpHumanoid = gov::humanoid(lpCharacter);

    std::cout << std::hex;
    std::cout << "Game: 0x" << game << '\n';
    std::cout << "Character: 0x" << lpCharacter << '\n';
    std::cout << std::dec;
    std::cout << "current walkspeed: " << modules::walkspeed(lpHumanoid) << '\n';

    modules::walkspeed(lpHumanoid, walkspeedValue); // writing walkspeed
    std::cout << "walkspeed was set to: " << modules::walkspeed(lpHumanoid) << '\n';

    return 0;
}
