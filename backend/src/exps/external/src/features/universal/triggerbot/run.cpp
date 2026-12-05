#include "dm.hpp"
#include <Windows.h>
#include <chrono>
#include <thread>

namespace triggerbot {

static bool over() {
    auto pid = memory::processId();
    if (!pid)
        return false;

    POINT p{};
    if (!GetCursorPos(&p))
        return false;

    HWND hwnd = WindowFromPoint(p);
    if (!hwnd)
        return false;

    DWORD owner = 0;
    GetWindowThreadProcessId(hwnd, &owner);
    return owner == pid;
}

int run(bool) {
    auto sendClick = [](DWORD flags) {
        INPUT in{};
        in.type = INPUT_MOUSE;
        in.mi.dwFlags = flags;
        SendInput(1, &in, sizeof(INPUT));
    };

    auto next = std::chrono::steady_clock::time_point{};
    auto reaction = std::chrono::steady_clock::time_point{};
    uintptr_t seen = 0;
    bool holding = false;
    while (true) {
        bool menu = false;
        if (!api::ready() || !localplayer::menuIsOpened(menu) || menu ||
            !features::on(features::Name::Triggerbot)) {
            if (holding) {
                sendClick(MOUSEEVENTF_LEFTUP);
                holding = false;
            }
            seen = 0;
            next = {};
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            continue;
        }

        auto now = std::chrono::steady_clock::now();
        if (holding) {
            if (now < next && input::focused()) {
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
                continue;
            }

            sendClick(MOUSEEVENTF_LEFTUP);
            holding = false;
            next = std::chrono::steady_clock::now() + std::chrono::milliseconds(delay());
            continue;
        }

        if (!input::focused()) {
            seen = 0;
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            continue;
        }

        bool silent = features::on(features::Name::Aimbot) && aimbot::silent();
        auto player = silent ? api::current()->silentTarget.load() : target(memory::base());
        if (!player) {
            seen = 0;
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            continue;
        }
        if (player != seen) {
            seen = player;
            next = {};
            reaction = std::chrono::steady_clock::now() + std::chrono::milliseconds(reactionTime());
        }
        if (now < next) {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            continue;
        }
        if (std::chrono::steady_clock::now() < reaction) {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            continue;
        }

        if (!over()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            continue;
        }

        if (input::focused()) {
            sendClick(MOUSEEVENTF_LEFTDOWN);
            holding = true;
            next = std::chrono::steady_clock::now() + std::chrono::milliseconds(25);
        }
    }
}

}
