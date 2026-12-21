#pragma once
#include <string>
#include <vector>
#include "Types.h"

namespace Formatter {
    std::string processTable(const std::vector<Process>& processes);
    std::string scheduleResult(const ScheduleResult& result);
}
