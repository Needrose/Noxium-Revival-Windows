#pragma once

#include "../../include/dm.hpp"

namespace script {

using uptr = uintptr_t;

struct Data {
    uptr game;
    uptr sc;
    uptr plm;
};

struct Saved {
    uptr sc;
    uptr plm;
    uptr inst;
    uptr bc;
    uptr data;
    uptr size;
    uptr self;
    uint8_t bypass;
    uptr buf;
    uptr len;
};

std::vector<uint8_t> package(const std::string& path);
bool attached();
bool open(Data& data);
uptr bytecode(uptr inst);
uptr donor(const Data& data);
bool swap(const Data& data, uptr inst, const std::vector<uint8_t>& buf, Saved& out);
void rst(const Saved& saved);

}
