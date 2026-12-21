#pragma once
#include <string>
#include <vector>
#include "Types.h"

class Memory {
public:
    CommandResult handle(const std::vector<std::string>& tokens);
};
