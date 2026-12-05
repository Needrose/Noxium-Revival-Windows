#include "dm.hpp"
#include <Windows.h>
#include <array>
#include <atomic>
#include <chrono>
#include <mutex>
#include <thread>
#include <cmath>

namespace input {

static std::array<std::atomic<DWORD>, 256> presses{};
static std::array<bool, 256> down{};
static std::atomic<uint64_t> change = 0;

static DWORD foregroundPid() {
    HWND hwnd = GetForegroundWindow();
    if (!hwnd)
        return 0;
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    return pid;
}

static HWND findRobloxWindow(DWORD pid) {
    struct Search {
        DWORD pid;
        HWND hwnd;
        LONG area;
    } s{pid, nullptr, 0};

    EnumWindows([](HWND hwnd, LPARAM lp) -> BOOL {
        auto* ctx = reinterpret_cast<Search*>(lp);
        DWORD wpid = 0;
        GetWindowThreadProcessId(hwnd, &wpid);
        if (wpid == ctx->pid && IsWindowVisible(hwnd)) {
            RECT r{};
            if (GetClientRect(hwnd, &r) && r.right > 0 && r.bottom > 0) {
                LONG area = r.right * r.bottom;
                if (area > ctx->area) {
                    ctx->hwnd = hwnd;
                    ctx->area = area;
                }
            }
        }
        return TRUE;
    }, reinterpret_cast<LPARAM>(&s));

    return s.hwnd;
}

static LRESULT CALLBACK kbProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION) {
        auto* kb = reinterpret_cast<KBDLLHOOKSTRUCT*>(lParam);
        if (kb->vkCode < presses.size()) {
            if (wParam == WM_KEYUP || wParam == WM_SYSKEYUP) {
                down[kb->vkCode] = false;
            } else if ((wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) &&
                kb->dwExtraInfo != static_cast<ULONG_PTR>(clickEvent) && !down[kb->vkCode]) {
                down[kb->vkCode] = true;
                presses[kb->vkCode] = foregroundPid();
                ++change;
            }
        }
    }
    return CallNextHookEx(nullptr, nCode, wParam, lParam);
}

static LRESULT CALLBACK mouseProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION) {
        auto* ms = reinterpret_cast<MSLLHOOKSTRUCT*>(lParam);
        if (ms->dwExtraInfo != static_cast<ULONG_PTR>(clickEvent) && !(ms->flags & LLMHF_INJECTED)) {
            int vk = -1;
            if (wParam == WM_LBUTTONDOWN) vk = VK_LBUTTON;
            else if (wParam == WM_RBUTTONDOWN) vk = VK_RBUTTON;
            else if (wParam == WM_MBUTTONDOWN) vk = VK_MBUTTON;
            else if (wParam == WM_XBUTTONDOWN) {
                vk = (HIWORD(ms->mouseData) == XBUTTON1) ? VK_XBUTTON1 : VK_XBUTTON2;
            }
            if (vk >= 0 && static_cast<size_t>(vk) < presses.size()) {
                presses[vk] = foregroundPid();
                ++change;
            }
        }
    }
    return CallNextHookEx(nullptr, nCode, wParam, lParam);
}

static void listen() {
    HHOOK kbHook = SetWindowsHookExW(WH_KEYBOARD_LL, kbProc, nullptr, 0);
    HHOOK msHook = SetWindowsHookExW(WH_MOUSE_LL, mouseProc, nullptr, 0);
    if (!kbHook && !msHook)
        return;

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (kbHook) UnhookWindowsHookEx(kbHook);
    if (msHook) UnhookWindowsHookEx(msHook);
}

static void start() {
    static std::once_flag once;
    std::call_once(once, [] { std::thread(listen).detach(); });
}

bool key(int code) {
    if (code <= 0 || code >= 256)
        return false;
    return (GetAsyncKeyState(code) & 0x8000) != 0;
}

bool key(const std::vector<int>& codes) {
    if (codes.empty())
        return false;

    for (int code : codes) {
        if (!held(code))
            return false;
    }
    return true;
}

bool tap(int code) {
    if (code <= 0 || code >= 256)
        return false;

    INPUT inputs[2]{};
    inputs[0].type = INPUT_KEYBOARD;
    inputs[0].ki.wVk = static_cast<WORD>(code);
    inputs[1].type = INPUT_KEYBOARD;
    inputs[1].ki.wVk = static_cast<WORD>(code);
    inputs[1].ki.dwFlags = KEYEVENTF_KEYUP;

    if (SendInput(1, &inputs[0], sizeof(INPUT)) != 1)
        return false;
    std::this_thread::sleep_for(std::chrono::milliseconds(40));
    SendInput(1, &inputs[1], sizeof(INPUT));
    return true;
}

bool button(int code) {
    if (code <= 0 || code >= 256)
        return false;
    return (GetAsyncKeyState(code) & 0x8000) != 0;
}

bool held(int code) {
    return key(code);
}

bool button(const std::vector<int>& codes) {
    return key(codes);
}

bool position(const visual::State& state, visual::Vec2& point) {
    if (state.width <= 0 || state.height <= 0)
        return false;

    HWND hwnd = findRobloxWindow(memory::processId());
    if (!hwnd)
        return false;

    RECT client{};
    if (!GetClientRect(hwnd, &client) || client.right <= 0 || client.bottom <= 0)
        return false;

    POINT origin{0, 0};
    ClientToScreen(hwnd, &origin);

    POINT mouse{};
    if (!GetCursorPos(&mouse))
        return false;

    float scaleX = state.width / static_cast<float>(client.right);
    float scaleY = state.height / static_cast<float>(client.bottom);
    point.x = static_cast<float>(mouse.x - origin.x) * scaleX;
    point.y = static_cast<float>(mouse.y - origin.y) * scaleY;

    return point.x >= 0 && point.x <= state.width && point.y >= 0 && point.y <= state.height;
}

bool move(const visual::State& state, const visual::Vec2& point) {
    if (!std::isfinite(point.x) || !std::isfinite(point.y))
        return false;
    if (point.x < 0 || point.x > state.width || point.y < 0 || point.y > state.height)
        return false;

    HWND hwnd = findRobloxWindow(memory::processId());
    if (!hwnd)
        return false;

    RECT client{};
    if (!GetClientRect(hwnd, &client) || client.right <= 0 || client.bottom <= 0)
        return false;

    POINT origin{0, 0};
    ClientToScreen(hwnd, &origin);

    float scaleX = static_cast<float>(client.right) / state.width;
    float scaleY = static_cast<float>(client.bottom) / state.height;
    int x = origin.x + static_cast<int>(std::lround(point.x * scaleX));
    int y = origin.y + static_cast<int>(std::lround(point.y * scaleY));

    return focused() && SetCursorPos(x, y) != 0;
}

bool pressed(int code) {
    if (code < 0 || code >= 256)
        return false;

    auto* client = api::current();
    return client && client->keys[code].exchange(false);
}

// windows keycodes are different
DWORD take(int code) {
    start();
    if (code < 0 || code >= static_cast<int>(presses.size()))
        return 0;
    return presses[code].exchange(0);
}

static bool front() {
    DWORD pid = foregroundPid();
    if (!pid)
        return false;
    if (api::current())
        return pid == memory::processId();
    return findRobloxWindow(pid) != nullptr;
}

void update() {
    auto* client = api::current();
    if (!client)
        return;

    if (!front()) {
        client->input = false;
        client->inputId = UINT64_MAX;
        return;
    }

    auto id = change.load();
    if (client->inputId == id)
        return;

    bool menu = false;
    bool textbox = false;
    client->input = localplayer::menuIsOpened(menu) && !menu &&
        localplayer::textboxIsFocused(textbox) && !textbox;
    client->inputId = id;
}

bool focused() {
    auto* client = api::current();
    if (!client)
        return front();

    if (client->inputId != change.load() && client->inputId != UINT64_MAX)
        update();

    return client->input.load(std::memory_order_relaxed) && client->inputId == change.load();
}

bool flyFocused() {
    return focused();
}

}
