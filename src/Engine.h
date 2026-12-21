#pragma once
#include <string>
#include "Types.h"
#include "bonus/Memory.h"
#include "core/Scheduler.h"

class Engine {
public:
    CommandResult execute(const std::string& rawInput);

private:
    Scheduler scheduler_;
    Memory memory_;
};
