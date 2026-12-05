#include "dm.hpp"
#include <Windows.h>
#include <timeapi.h>
#include <TlHelp32.h>
#include <cstring>
#include <algorithm>
#include <thread>
#include <array>
#include <chrono>
#include <limits>
#include <csignal>

namespace api {

static bool processTimes(DWORD pid, uint64_t& sec, uint64_t& usec) {
    HANDLE proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!proc)
        return false;
    FILETIME create{}, exit{}, kernel{}, user{};
    bool ok = GetProcessTimes(proc, &create, &exit, &kernel, &user) != 0;
    CloseHandle(proc);
    if (!ok)
        return false;
    ULARGE_INTEGER uli{};
    uli.LowPart = create.dwLowDateTime;
    uli.HighPart = create.dwHighDateTime;
    uint64_t us = uli.QuadPart / 10;
    sec = us / 1000000;
    usec = us % 1000000;
    return true;
}

static std::atomic_flag closing = ATOMIC_FLAG_INIT;

static void quit(int) {
    closing.test_and_set(std::memory_order_relaxed);
}

bool stopping() {
    return closing.test(std::memory_order_relaxed);
}

std::vector<Process> robloxProcesses() {
    std::vector<Process> out;

    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE)
        return out;

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);

    if (Process32FirstW(snap, &entry)) {
        do {
            if (_wcsicmp(entry.szExeFile, L"RobloxPlayerBeta.exe") != 0)
                continue;

            uint64_t sec = 0, usec = 0;
            if (!processTimes(entry.th32ProcessID, sec, usec))
                continue;

            Process proc{entry.th32ProcessID, sec, usec};
            HANDLE task = nullptr;

            if (memory::inspect(proc.pid, task, proc.image)) {
                auto ptr = Offsets::FakeDataModel::Pointer;
                auto offset = Offsets::FakeDataModel::RealDataModel;

                uintptr_t fake = 0;
                uintptr_t game = 0;

                proc.ready = memory::read(task, proc.image + ptr, &fake, sizeof(fake)) && memory::valid(fake) &&
                    memory::read(task, fake + offset, &game, sizeof(game)) && memory::valid(game);

                CloseHandle(task);
            }

            out.push_back(proc);
        } while (Process32NextW(snap, &entry));
    }

    CloseHandle(snap);
    return out;
}

Attachment::~Attachment() {
    if (target.process)
        CloseHandle(target.process);
}

Client::Client(const config::Data& defaults) : settings(std::make_shared<config::State>(defaults)), server(settings) {
    server.route = [this](const std::string& method, const std::string& path, const std::string& body) -> std::pair<int, std::string> {
        auto attached = std::atomic_load(&handle);

        if (path == "players" || path.rfind("players/", 0) == 0) {
            if (!attached)
                return {503, {}};

            bind(this);
            return playerRequest(method, path, body);
        }

        if (path == "instances" || path.rfind("instances/", 0) == 0) {
            if (!attached)
                return {503, {}};

            bind(this);
            return instanceRequest(method, path);
        }

        if (path == "game") {
            if (!attached)
                return {503, {}};

            bind(this);
            return gameRequest(method, path);
        }

        if (path != "execute" || method != "POST")
            return {405, {}}; // executor isnt ported yet

#ifndef HAS_EXECUTOR
        return {501, {}};
#else
        if (!attached)
            return {503, {}};

        if (body.empty())
            return {400, {}};

        std::lock_guard<std::mutex> hold(lock);

        if (jobs.size() >= 4)
            return {429, {}};

        auto id = ++nextId;
        jobs.push_back(body);

        return {202, "{\"id\":" + std::to_string(id) + ",\"state\":\"queued\"}"};
#endif
    };
}

bool Client::attach(const Process& value) {
    auto target = std::make_shared<Attachment>();

    if (!memory::inspect(value.pid, target->target.process, target->target.image))
        return false;

    target->target.pid = value.pid;

    uint64_t sec = 0, usec = 0;
    if (!processTimes(value.pid, sec, usec) || sec != value.sec || usec != value.usec)
        return false;

    clear();
    proc = value;
    std::atomic_store(&handle, std::move(target));

    return true;
}

void Client::detach() {
    {
        std::lock_guard<std::mutex> hold(lock);
        jobs.clear();
        std::atomic_store(&handle, std::shared_ptr<Attachment>{});
        proc = {};
    }

    clear();
}

void Client::clear() {
    flying = false;
    moved = false;
    silentTarget = 0;
    click = false;
    input = false;
    inputId = UINT64_MAX;
    game = 0;
    ++epoch;

    std::scoped_lock hold(player.lock, npcs.lock, wall, playersLock);

    walls.reset();
    frames = {};
    poses.clear();
    headshots.clear();

    for (auto& key : keys)
        key = false;

    player.data = {};
    player.next = {};

    npcs.saved.clear();
}

static thread_local Client* bound = nullptr;
static thread_local std::shared_ptr<Attachment> active;
static thread_local memory::Target empty;
static thread_local config::Data options{};

void bind(Client* client) {
    bound = client;
    refresh();
}

bool refresh() {
    if (!bound) {
        memory::use(nullptr);
        active.reset();
        return false;
    }

    options = bound->settings->current();

    auto target = std::atomic_load(&bound->handle);
    memory::use(target ? &target->target : &empty);
    active = std::move(target);

    auto game = bound->game.load();

    return active && game && gov::game(memory::base()) == game;
}

bool ready() {
    return !bound || refresh();
}

Client* current() {
    return bound;
}

Store& store() {
    return bound->saved;
}

bool nextScript(std::string& source) {
    if (!bound)
        return false;

    std::lock_guard<std::mutex> hold(bound->lock);

    if (std::atomic_load(&bound->handle) != active)
        return false;

    if (bound->jobs.empty())
        return false;

    source = std::move(bound->jobs.front());
    bound->jobs.pop_front();

    return true;
}

Core::Core(const config::Data& value) : defaults(value) {}

bool Core::update(std::vector<Process> list) {
    std::sort(list.begin(), list.end(), [](const Process& left, const Process& right) {
        if (left.sec != right.sec)
            return left.sec < right.sec;

        if (left.usec != right.usec)
            return left.usec < right.usec;

        return left.pid < right.pid;
    });

    list.erase(std::unique(list.begin(), list.end()), list.end());

    for (auto& client : clients) {
        if (client->proc.pid && std::find(list.begin(), list.end(), client->proc) == list.end())
            client->detach();
    }

    for (const auto& proc : list) {
        auto found = std::find_if(clients.begin(), clients.end(), [&](const auto& client) {
            return client->proc == proc;
        });

        if (found != clients.end()) {
            (*found)->proc = proc;
            continue;
        }

        if (!proc.ready)
            continue;

        auto free = std::find_if(clients.begin(), clients.end(), [](const auto& client) {
            return client->proc.pid == 0;
        });

        if (free != clients.end()) {
            if (!(*free)->attach(proc))
                return false;

            continue;
        }

        if (clients.size() > std::numeric_limits<uint16_t>::max() - 6760)
            return false;

        auto client = std::make_unique<Client>(defaults);

        if (!client->attach(proc))
            return false;

        if (!client->server.start(static_cast<uint16_t>(6760 + clients.size())))
            return false;

        clients.push_back(std::move(client));
    }

    return true;
}

int Core::run() {
    std::signal(SIGINT, quit);
    std::signal(SIGTERM, quit);

    timeBeginPeriod(1);

    size_t started = 0;
    auto next = std::chrono::steady_clock::time_point{};

    while (true) {
        if (stopping()) {
            for (auto& client : clients) {
                if (client->fly.joinable())
                    client->fly.join();
                if (client->freecam.joinable())
                    client->freecam.join();
                if (client->aim.joinable())
                    client->aim.join();
            }

            timeEndPeriod(1);
            return 0;
        }

        auto now = std::chrono::steady_clock::now();

        if (now >= next) {
            auto list = robloxProcesses();
            update(list);

            for (auto& client : clients) {
                bind(client.get());
                auto game = active ? gov::game(memory::base()) : 0;

                if (client->game != game) {
                    client->clear();
                    client->game = game;
                }
            }

            next = now + std::chrono::seconds(1);
        }

        while (started < clients.size()) {
            auto client = clients[started++].get();
            bind(client);
            features::start();

            std::thread([client] {
                bind(client);
                uint64_t epoch = 0;

                while (true) {
                    if (!ready()) {
                        client->saved.values.clear();
                    } else {
                        if (epoch != client->epoch) {
                            client->saved.values.clear();
                            epoch = client->epoch;
                        }

                        features::update();
                    }

                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                }
            }).detach();
        }

        std::array<DWORD, 256> pressed{};

        for (int code = 0; code < 256; ++code)
            pressed[code] = input::take(code);

        for (const auto& client : clients) {
            bind(client.get());

            if (ready()) {
                input::update();
                clicktp::run();
            } else {
                client->input = false;
                client->inputId = UINT64_MAX;
                client->click = false;
            }

            if (!input::focused()) {
                for (auto& down : client->keys)
                    down = false;
                continue;
            }

            const auto& settings = config::current();
            auto pid = memory::processId();
            bool jump = features::on(features::Name::Infjump);

            if (!jump)
                client->keys[VK_SPACE] = false;

            for (int code = 0; code < 256; ++code) {
                if (code == VK_SPACE && !jump)
                    continue;

                if (pressed[code] == pid)
                    client->keys[code] = true;
            }

            for (const auto& [name, codes] : settings.toggles()) {
                for (int code : codes) {
                    if (pressed[code] == pid) {
                        bool held = true;
                        for (int other : codes) {
                            if (other != code && !input::held(other)) {
                                held = false;
                                break;
                            }
                        }
                        if (held)
                            client->settings->toggle(name);
                        break;
                    }
                }
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}

}

namespace config {

const Data& current() {
    return api::current() ? api::options : settings;
}

}
