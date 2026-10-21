#include "dm.hpp"
#include <iostream>
#include <charconv>

static int number(const char* text) {
    std::string value(text);
    int out = 0;
    auto result = std::from_chars(value.data(), value.data() + value.size(), out);
    if (result.ec != std::errc{} || result.ptr != value.data() + value.size() || out <= 0)
        throw std::runtime_error("couldn't find");
    return out;
}

int main(int argc, char** argv) {

    try {
        pid_t pid = 0;
        int timeout = 120;
        std::string output = "offsets.hpp";

        for (int i = 1; i < argc; ++i) {
            std::string arg = argv[i];
            if (arg == "--help") {
                std::cout << "dumper [--pid n] [--output path] [--viewport width height] [--timeout seconds]\n"
                             "join the existing Dumper9000 fixture scene first\n"
                             "only a complete dump is written; the backend header is not replaced automatically\n";
                return 0;
            } else if (arg == "--pid" && i + 1 < argc) {
                pid = number(argv[++i]);
            } else if (arg == "--output" && i + 1 < argc) {
                output = argv[++i];
            } else if (arg == "--viewport" && i + 2 < argc) {
                dump::width = number(argv[++i]);
                dump::height = number(argv[++i]);
            } else if (arg == "--timeout" && i + 1 < argc) {
                timeout = number(argv[++i]);
            } else {
                throw std::runtime_error("couldn't find");
            }
        }

        dump::started = std::chrono::steady_clock::now();
        dump::deadline = dump::started + std::chrono::seconds(timeout);
        std::cout << std::unitbuf;

        if (!memory::attach(pid))
            throw std::runtime_error("couldn't find");

        gov::scan();
        instance::scan();
        visualengine::scan();

        auto hum = player::scan();
        humanoid::scan(hum);
        basepart::scan();

        dump::save(output);
        memory::close();
        return 0;
    } catch (const std::exception&) {
        memory::close();
        std::cerr << "couldn't find\n";
        return 1;
    }
}
