#include "dm.hpp"
#include <nlohmann/json.hpp>
#include <Windows.h>
#include <ShlObj.h>
#include <charconv>
#include <cmath>
#include <limits>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <map>

namespace config {

using json = nlohmann::json;

// for other threads to read the config
Data settings;

static const json& object(const Data& data) {
    static const json empty = json::object();
    return data.root ? *static_cast<const json*>(data.root.get()) : empty;
}

static Data keep(json root) {
    Data data;
    data.root = std::make_shared<const json>(std::move(root));
    data.read();
    return data;
}

static const json* valuePtr(const Data& data, const char* group, const char* key) {
    const auto& root = object(data);
    if (!root.is_object())
        return nullptr;
    auto git = root.find(group);
    if (git == root.end() || !git->is_object())
        return nullptr;
    auto kit = git->find(key);
    if (kit == git->end())
        return nullptr;
    return &(*kit);
}

bool Data::boolean(const char* group, const char* key) const {
    auto* v = valuePtr(*this, group, key);
    if (!v) return false;
    if (v->is_boolean()) return v->get<bool>();
    if (v->is_number()) return v->get<double>() != 0.0;
    return false;
}

int Data::integer(const char* group, const char* key) const {
    auto* v = valuePtr(*this, group, key);
    if (!v) return 0;
    if (v->is_boolean()) return v->get<bool>() ? 1 : 0;
    if (v->is_number()) return static_cast<int>(v->get<double>());
    return 0;
}

float Data::number(const char* group, const char* key) const {
    auto* v = valuePtr(*this, group, key);
    if (!v) return 0.0f;
    if (v->is_boolean()) return v->get<bool>() ? 1.0f : 0.0f;
    if (v->is_number()) return static_cast<float>(v->get<double>());
    return 0.0f;
}

std::string Data::text(const char* group, const char* key) const {
    auto* v = valuePtr(*this, group, key);
    if (!v || !v->is_string())
        return {};
    return v->get<std::string>();
}

std::vector<std::string> Data::strings(const char* group, const char* key) const {
    std::vector<std::string> out;
    auto* list = valuePtr(*this, group, key);
    if (!list || !list->is_array())
        return out;

    for (const auto& item : *list) {
        if (!item.is_string())
            return {};
        out.emplace_back(item.get<std::string>());
    }

    return out;
}

static bool rangeValue(const std::string& text, Range& out) {
    auto dash = text.find('-');
    if (dash == std::string::npos) return false;
    auto a = std::from_chars(text.data(), text.data() + dash, out.min);
    auto b = std::from_chars(text.data() + dash + 1, text.data() + text.size(), out.max);
    return a.ec == std::errc{} && b.ec == std::errc{} && a.ptr == text.data() + dash &&
        b.ptr == text.data() + text.size() && out.min >= 0 && out.min <= out.max;
}

Range Data::range(const char* group, const char* field) const {
    Range out;
    rangeValue(text(group, field), out);
    return out;
}

static int lookup(std::string name) {
    for (char& c : name)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

    static const std::map<std::string, int> names{
        {"a", 'A'}, {"b", 'B'}, {"c", 'C'}, {"d", 'D'}, {"e", 'E'},
        {"f", 'F'}, {"g", 'G'}, {"h", 'H'}, {"i", 'I'}, {"j", 'J'},
        {"k", 'K'}, {"l", 'L'}, {"m", 'M'}, {"n", 'N'}, {"o", 'O'},
        {"p", 'P'}, {"q", 'Q'}, {"r", 'R'}, {"s", 'S'}, {"t", 'T'},
        {"u", 'U'}, {"v", 'V'}, {"w", 'W'}, {"x", 'X'}, {"y", 'Y'},
        {"z", 'Z'},
        {"0", '0'}, {"1", '1'}, {"2", '2'}, {"3", '3'}, {"4", '4'},
        {"5", '5'}, {"6", '6'}, {"7", '7'}, {"8", '8'}, {"9", '9'},
        {"f1", VK_F1}, {"f2", VK_F2}, {"f3", VK_F3}, {"f4", VK_F4},
        {"f5", VK_F5}, {"f6", VK_F6}, {"f7", VK_F7}, {"f8", VK_F8},
        {"f9", VK_F9}, {"f10", VK_F10}, {"f11", VK_F11}, {"f12", VK_F12},
        {"f13", VK_F13}, {"f14", VK_F14}, {"f15", VK_F15}, {"f16", VK_F16},
        {"f17", VK_F17}, {"f18", VK_F18}, {"f19", VK_F19}, {"f20", VK_F20},
        {"shift", VK_SHIFT},
        {"control", VK_CONTROL},
        {"ctrl", VK_CONTROL},
        {"option", VK_MENU},
        {"alt", VK_MENU},
        {"command", VK_LWIN},
        {"cmd", VK_LWIN},
        {"space", VK_SPACE},
        {"tab", VK_TAB},
        {"escape", VK_ESCAPE},
        {"right shift", VK_RSHIFT},
        {"right control", VK_RCONTROL},
        {"right option", VK_RMENU},
        {"right command", VK_RWIN},
        {"caps lock", VK_CAPITAL},
        {"enter", VK_RETURN},
        {"return", VK_RETURN},
        {"delete", VK_BACK},
        {"backspace", VK_BACK},
        {"-", VK_OEM_MINUS},
        {"=", VK_OEM_PLUS},
        {"[", VK_OEM_4},
        {"]", VK_OEM_6},
        {"\\", VK_OEM_5},
        {";", VK_OEM_1},
        {"'", VK_OEM_7},
        {",", VK_OEM_COMMA},
        {".", VK_OEM_PERIOD},
        {"/", VK_OEM_2},
        {"`", VK_OEM_3},
        {"left", VK_LEFT},
        {"right", VK_RIGHT},
        {"down", VK_DOWN},
        {"up", VK_UP},
        {"left mouse", VK_LBUTTON},
        {"left click", VK_LBUTTON},
        {"right mouse", VK_RBUTTON},
        {"right click", VK_RBUTTON},
        {"middle mouse", VK_MBUTTON},
        {"middle click", VK_MBUTTON},
        {"mouse 4", VK_XBUTTON1},
        {"mouse 5", VK_XBUTTON2}
    };

    auto it = names.find(name);
    return it == names.end() ? -1 : it->second;
}

static bool parseBinding(const json* value, std::vector<int>& out, bool mouse) {
    if (!value)
        return false;

    if (value->is_number() && !value->is_boolean()) {
        double n = value->get<double>();
        if (!std::isfinite(n) || n != std::trunc(n) || n < -1 || n >= (mouse ? 32 : 256))
            return false;
        if (n >= 0)
            out.push_back(static_cast<int>(n));
        return true;
    }

    if (!value->is_string())
        return false;

    std::string text = value->get<std::string>();
    size_t start = 0;
    while (start < text.size()) {
        auto end = text.find('+', start);
        auto part = text.substr(start, end == std::string::npos ? end : end - start);
        auto first = part.find_first_not_of(" \t\r\n");
        auto last = part.find_last_not_of(" \t\r\n");
        if (first == std::string::npos)
            return false;
        int code = lookup(part.substr(first, last - first + 1));
        if (code < 0)
            return false;
        out.push_back(code);
        if (end == std::string::npos)
            return true;
        start = end + 1;
    }
    return false;
}

static bool bindable(const std::string& group, const std::string& field) {
    return field == "toggle" || ((group == "aimbot" || group == "clicktp") && field == "trigger") ||
        (group == "fly" && (field == "forward" || field == "back" || field == "left" ||
        field == "right" || field == "up" || field == "down"));
}

std::vector<int> Data::binding(const char* group, const char* field) const {
    std::vector<int> out;
    bool mouse = std::string(field) == "trigger";
    if (!parseBinding(valuePtr(*this, group, field), out, mouse))
        out.clear();
    return out;
}

void Data::read() {
    whitelist.universal = boolean("whitelist", "universal");
    whitelist.players = strings("whitelist", "players");
    whitelist.aimbot = strings("whitelist", "aimbot");
    whitelist.esp = strings("whitelist", "esp");
    whitelist.hitboxexpander = strings("whitelist", "hitboxexpander");

    for (auto* list : {&whitelist.players, &whitelist.aimbot, &whitelist.esp, &whitelist.hitboxexpander}) {
        for (auto& name : *list)
            for (auto& c : name)
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }

    esp.enabled = boolean("esp", "enabled");
    esp.toggle = binding("esp", "toggle");
    esp.stabilizer = boolean("esp", "stabilizer");
    esp.smoothing = boolean("esp", "smoothing");
    esp.friendcheck = boolean("esp", "friendcheck");
    esp.allowLocalplayer = boolean("esp", "allow_localplayer");
    esp.allowLocalplayerTeam = boolean("esp", "allow_localplayer_team");
    esp.humanoids = boolean("esp", "humanoids");
    esp.playerName = boolean("esp", "player_name");
    esp.healthLabel = boolean("esp", "health_label");
    esp.healthBar = boolean("esp", "health_bar");
    esp.distanceLimitMax = number("esp", "distance_limit_max");

    aimbot.enabled = boolean("aimbot", "enabled");
    aimbot.toggle = binding("aimbot", "toggle");
    aimbot.trigger = binding("aimbot", "trigger");
    aimbot.mode = text("aimbot", "mode");
    aimbot.part = text("aimbot", "part");
    aimbot.closestTo = text("aimbot", "closest_to");
    aimbot.lockOn = boolean("aimbot", "lock_on");
    aimbot.teamcheck = boolean("aimbot", "teamcheck");
    aimbot.friendcheck = boolean("aimbot", "friendcheck");
    aimbot.alivecheck = boolean("aimbot", "alivecheck");
    aimbot.wallcheck = boolean("aimbot", "wallcheck");
    aimbot.humanoids = boolean("aimbot", "humanoids");

    fovcircle.enabled = boolean("fovcircle", "enabled");
    fovcircle.fill = boolean("fovcircle", "fill");
    fovcircle.fillTransparency = number("fovcircle", "fill_transparency");
    fovcircle.radius = number("fovcircle", "radius");
    fovcircle.thickness = number("fovcircle", "thickness");
    fovcircle.color = text("fovcircle", "color");

    triggerbot.enabled = boolean("triggerbot", "enabled");
    triggerbot.toggle = binding("triggerbot", "toggle");
    triggerbot.teamcheck = boolean("triggerbot", "teamcheck");
    triggerbot.friendcheck = boolean("triggerbot", "friendcheck");
    triggerbot.alivecheck = boolean("triggerbot", "alivecheck");
    triggerbot.wallcheck = boolean("triggerbot", "wallcheck");
    triggerbot.delay = integer("triggerbot", "delay");
    triggerbot.randomizedDelay = range("triggerbot", "randomized_delay_range");
    triggerbot.randomizedDelay.enabled = boolean("triggerbot", "randomized_delay");
    triggerbot.randomizedReactionTime = range("triggerbot", "randomized_reaction_time_range");
    triggerbot.randomizedReactionTime.enabled = boolean("triggerbot", "randomized_reaction_time");
    triggerbot.humanoids = boolean("triggerbot", "humanoids");

    fly.enabled = boolean("fly", "enabled");
    fly.toggle = binding("fly", "toggle");
    fly.speed = number("fly", "speed");
    fly.hover = number("fly", "hover");
    fly.forward = binding("fly", "forward");
    fly.left = binding("fly", "left");
    fly.back = binding("fly", "back");
    fly.right = binding("fly", "right");
    fly.up = binding("fly", "up");
    fly.down = binding("fly", "down");

    walkspeed.enabled = boolean("walkspeed", "enabled");
    walkspeed.speed = number("walkspeed", "speed");

    jumppower.enabled = boolean("jumppower", "enabled");
    jumppower.value = number("jumppower", "value");

    jumpheight.enabled = boolean("jumpheight", "enabled");
    jumpheight.value = number("jumpheight", "value");

    usejumppower.enabled = boolean("usejumppower", "enabled");
    usejumppower.value = boolean("usejumppower", "value");

    velocityspeed.enabled = boolean("velocityspeed", "enabled");
    velocityspeed.speed = number("velocityspeed", "speed");

    freecam.enabled = boolean("freecam", "enabled");
    freecam.toggle = binding("freecam", "toggle");
    freecam.speed = number("freecam", "speed");

    infjump.enabled = boolean("infjump", "enabled");
    infjump.toggle = binding("infjump", "toggle");

    clicktp.enabled = boolean("clicktp", "enabled");
    clicktp.toggle = binding("clicktp", "toggle");
    clicktp.trigger = binding("clicktp", "trigger");

    hitboxexpander.enabled = boolean("hitboxexpander", "enabled");
    hitboxexpander.size = number("hitboxexpander", "size");
    hitboxexpander.friendcheck = boolean("hitboxexpander", "friendcheck");
    hitboxexpander.humanoids = boolean("hitboxexpander", "humanoids");
    hitboxexpander.allowLocalplayer = boolean("hitboxexpander", "allow_localplayer");
    hitboxexpander.allowLocalplayerTeam = boolean("hitboxexpander", "allow_localplayer_team");

    gravity.enabled = boolean("gravity", "enabled");
    gravity.value = number("gravity", "value");

    fullbright.enabled = boolean("fullbright", "enabled");

    fov.enabled = boolean("fov", "enabled");
    fov.value = number("fov", "value");

    nofog.enabled = boolean("nofog", "enabled");
    unlockedcamerazoom.enabled = boolean("unlockedcamerazoom", "enabled");

    spectate.enabled = boolean("spectate", "enabled");
    spectate.username = text("spectate", "username");

    noclip.enabled = boolean("noclip", "enabled");
    noclip.toggle = binding("noclip", "toggle");
}

std::vector<std::pair<std::string, std::vector<int>>> Data::toggles() const {
    std::vector<std::pair<std::string, std::vector<int>>> out;
    const auto& root = object(*this);
    if (!root.is_object())
        return out;

    for (auto it = root.begin(); it != root.end(); ++it) {
        if (!it.value().is_object())
            continue;
        auto tit = it.value().find("toggle");
        if (tit == it.value().end())
            continue;
        std::vector<int> codes;
        if (parseBinding(&(*tit), codes, false) && !codes.empty())
            out.emplace_back(it.key(), std::move(codes));
    }

    return out;
}

// had to do this because of onedrive and shi
static std::filesystem::path documentsDirectory() {
    PWSTR path = nullptr;
    if (FAILED(SHGetKnownFolderPath(FOLDERID_Documents, KF_FLAG_DONT_VERIFY, nullptr, &path)) || !path)
        return {};

    std::filesystem::path out(path);
    CoTaskMemFree(path);
    return out;
}

Data load(const std::string& path) {
    std::filesystem::path source = path;

    if (auto documents = documentsDirectory(); !documents.empty()) {
        auto saved = documents / "Noxium" / "External" / "Configs" / "config.jsonc";
        if (std::ifstream check(saved); check)
            source = std::move(saved);
    }

    std::ifstream file(source, std::ios::binary);
    if (!file) {
        settings = Data{};
        return settings;
    }

    std::ostringstream text;
    text << file.rdbuf();
    settings = parse(text.str());
    return settings;
}

// bc windows doesnt support the same jsonc format
static std::string normalizeJsonc(const std::string& text) {
    std::string out;
    out.reserve(text.size());

    bool inString = false;
    bool escaped = false;
    bool inLineComment = false;
    bool inBlockComment = false;
    size_t pendingComma = std::string::npos;

    for (size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];

        if (inLineComment) {
            if (c == '\n') {
                inLineComment = false;
                out.push_back(c);
            }
            continue;
        }

        if (inBlockComment) {
            if (c == '*' && i + 1 < text.size() && text[i + 1] == '/') {
                inBlockComment = false;
                ++i;
            }
            continue;
        }

        if (inString) {
            out.push_back(c);
            if (escaped)
                escaped = false;
            else if (c == '\\')
                escaped = true;
            else if (c == '"')
                inString = false;
            continue;
        }

        if (c == '"') {
            inString = true;
            pendingComma = std::string::npos;
            out.push_back(c);
            continue;
        }

        if (c == '/' && i + 1 < text.size() && text[i + 1] == '/') {
            inLineComment = true;
            ++i;
            continue;
        }

        if (c == '/' && i + 1 < text.size() && text[i + 1] == '*') {
            inBlockComment = true;
            ++i;
            continue;
        }

        if (std::isspace(static_cast<unsigned char>(c))) {
            out.push_back(c);
            continue;
        }

        if (c == ',') {
            pendingComma = out.size();
            out.push_back(c);
            continue;
        }

        if (c == '}' || c == ']') {
            if (pendingComma != std::string::npos) {
                out.erase(pendingComma, 1);
                pendingComma = std::string::npos;
            }
            out.push_back(c);
            continue;
        }

        pendingComma = std::string::npos;
        out.push_back(c);
    }

    return out;
}

Data parse(const std::string& text) {
    json root = json::parse(normalizeJsonc(text), nullptr, false, true);
    if (root.is_discarded() || !root.is_object())
        return {};

    for (auto git = root.begin(); git != root.end(); ++git) {
        if (!git.value().is_object())
            return {};
        for (auto kit = git.value().begin(); kit != git.value().end(); ++kit) {
            const auto& item = kit.value();
            if (item.is_array()) {
                for (const auto& entry : item) {
                    if (!entry.is_string())
                        return {};
                }
                continue;
            }
            if (!item.is_string() && !item.is_number() && !item.is_boolean())
                return {};
            if (item.is_number() && !std::isfinite(item.get<double>()))
                return {};
        }
    }

    return keep(std::move(root));
}

bool readSettings(const Data& data, const std::string& group, std::string& outJson) {
    const auto& root = object(data);
    if (!root.is_object())
        return false;
    auto it = root.find(group);
    if (it == root.end())
        return false;
    outJson = it->dump();
    return true;
}

bool readSettings(const Data& data, std::string& outJson) {
    const auto& root = object(data);
    if (!root.is_object())
        return false;
    outJson = root.dump(2);
    return true;
}

bool updateSettings(Data& data, const std::string& group, const std::string& patchJson) {
    const auto& oldRoot = object(data);
    if (!oldRoot.is_object())
        return false;
    auto git = oldRoot.find(group);
    if (git == oldRoot.end() || !git->is_object())
        return false;

    json patch = json::parse(patchJson, nullptr, false, false);
    if (patch.is_discarded() || !patch.is_object())
        return false;

    json section = *git;
    for (auto pit = patch.begin(); pit != patch.end(); ++pit) {
        const std::string& key = pit.key();
        auto bit = git->find(key);
        if (bit == git->end())
            return false;

        const json& before = *bit;
        json after = pit.value();
        bool valid = false;

        if (bindable(group, key)) {
            std::vector<int> codes;
            valid = !after.is_boolean() && parseBinding(&after, codes, key == "trigger");
        } else if (before.is_boolean()) {
            valid = after.is_boolean();
        } else if (before.is_number()) {
            valid = after.is_number() && !after.is_boolean();
            double n = valid ? after.get<double>() : 0.0;
            valid = valid && std::isfinite(n);
            if (before.is_number_float()) {
                valid = valid && std::abs(n) <= std::numeric_limits<float>::max();
                if (valid) after = n;
            } else {
                valid = valid && n == std::trunc(n) &&
                    n >= std::numeric_limits<int>::min() &&
                    n <= std::numeric_limits<int>::max();
                if (valid) after = static_cast<int>(n);
            }
        } else if (before.is_string()) {
            valid = after.is_string();
            if (valid) {
                const auto& s = after.get_ref<const std::string&>();
                if (group == "aimbot" && key == "mode")
                    valid = (s == "Camera" || s == "Mouse" || s == "Silent" || s == "SilentGrab");
                if (group == "aimbot" && key == "closest_to")
                    valid = (s == "Player" || s == "Mouse" || s == "Hybrid");
                Range bounds;
                if (valid && rangeValue(before.get<std::string>(), bounds))
                    valid = rangeValue(s, bounds);
            }
        } else if (before.is_array()) {
            valid = after.is_array();
            if (valid) {
                for (const auto& item : after) {
                    if (!item.is_string()) {
                        valid = false;
                        break;
                    }
                }
            }
        }

        if (!valid)
            return false;

        section[key] = std::move(after);
    }

    json nextRoot = oldRoot;
    nextRoot[group] = std::move(section);
    data = keep(std::move(nextRoot));
    return true;
}

State::State(const Data& defaults) : initial(defaults), values(defaults) {}

Data State::current() const {
    std::lock_guard<std::mutex> hold(lock);
    return values;
}

Data State::defaults() const {
    return initial;
}

bool State::update(const std::string& group, const std::string& jsonText) {
    std::lock_guard<std::mutex> hold(lock);
    return updateSettings(values, group, jsonText);
}

bool State::load(const std::string& jsonText) {
    json root = json::parse(normalizeJsonc(jsonText), nullptr, false, true);
    if (root.is_discarded() || !root.is_object())
        return false;

    std::lock_guard<std::mutex> hold(lock);
    Data next = values;

    for (auto it = root.begin(); it != root.end(); ++it) {
        if (!it.value().is_object())
            return false;
        if (!updateSettings(next, it.key(), it.value().dump()))
            return false;
    }

    values = std::move(next);
    return true;
}

bool State::toggle(const std::string& group) {
    std::lock_guard<std::mutex> hold(lock);
    bool enabled = values.boolean(group.c_str(), "enabled");
    auto jsonText = enabled ? R"({"enabled":false})" : R"({"enabled":true})";
    return updateSettings(values, group, jsonText);
}

}
