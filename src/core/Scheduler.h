#pragma once
#include <string>
#include <vector>
#include "Types.h"

class Scheduler {
public:
    CommandResult handle(const std::vector<std::string> &tokens);

    const std::vector<Process> &processes() const { return processes_; }
    bool hasLastResult() const { return hasLastResult_; }
    const ScheduleResult &lastResult() const { return lastResult_; }
    const std::vector<ScheduleResult> &lastCompare() const { return lastCompare_; }

private:
    std::vector<Process> processes_;
    int nextId_ = 1;
    ScheduleResult lastResult_;
    bool hasLastResult_ = false;
    std::vector<ScheduleResult> lastCompare_;

    CommandResult hAdd(const std::vector<std::string> &tokens);

    CommandResult hDel(const std::vector<std::string> &tokens);

    CommandResult hDis(const std::vector<std::string> &tokens) const;

    CommandResult hReset(const std::vector<std::string> &tokens);

    CommandResult hRun(const std::vector<std::string> &tokens);

    CommandResult hCom(const std::vector<std::string> &tokens);

    CommandResult hMod(const std::vector<std::string> &tokens);
};
