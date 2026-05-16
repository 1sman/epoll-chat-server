#pragma once

#include "Buffer.h"

#include <string>

struct Connection {
    int fd{-1};
    std::string name;
    std::string room{"lobby"};
    Buffer input;
    Buffer output;
    bool closing{false};
};
