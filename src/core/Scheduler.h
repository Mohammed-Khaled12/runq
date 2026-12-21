#pragma once
#include <string>
#include <vector>
#include "Types.h"

class Scheduler {
public:
    CommandResult handle(const std::vector<std::string>& tokens);

private:
    std::vector<Process> processes_;
    int nextId_ = 1;
};
