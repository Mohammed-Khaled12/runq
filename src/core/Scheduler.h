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

    CommandResult hAdd(const std::vector<std::string>& tokens);
    CommandResult hDel(const std::vector<std::string>& tokens);
    CommandResult hDis(const std::vector<std::string>& tokens) const;
    CommandResult hReset(const std::vector<std::string>& tokens);
    CommandResult hRun(const std::vector<std::string>& tokens) const;
    CommandResult hCom(const std::vector<std::string>& tokens) const;
    CommandResult hMod(const std::vector<std::string>& tokens);

};
