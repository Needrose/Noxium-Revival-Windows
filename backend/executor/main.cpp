#include "dm.hpp"

int main(int argc, char** argv) {
    if (!memory::select(argc, argv))
        return 1;

    return script::execute(SCRIPTS "/default.luau") ? 0 : 1;
}
