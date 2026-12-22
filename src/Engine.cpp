#include "Engine.h"
#include <string>
#include <sstream>
#include <vector>


namespace {
    std::vector<std::string> tokenize(const std::string &s) {
        std::stringstream ss(s);
        std::vector<std::string> tokenzzz;
        std::string token;
        while (ss >> token) {
            tokenzzz.push_back(token);
        }
        return tokenzzz;
    }

    std::string lowerit(std::string s) {
        for (char &c: s) {
            if (c >= 'A' && c <= 'Z') {
                c += 'a' - 'A';
            }
        }
        return s;
    }

    bool isMemory(const std::vector<std::string> &lowerTokens) {
        if (lowerTokens.size() < 2) return false;

        static const std::vector<std::string> memCmds = {
            "add block",
            "display memory",
            "add request",
            "reset memory",
            "run firstfit",
            "run bestfit",
            "run worstfit"
        };

        const std::string cmd = lowerTokens[0] + " " + lowerTokens[1];
        for (const auto &m: memCmds) {
            if (cmd == m) return true;
        }
        return false;
    }

    bool isScheduler(const std::vector<std::string> &lowerTokens) {
        if (lowerTokens.empty()) return false;

        static const std::vector<std::string> schCmds = {
            "reset",
            "compare",
            "run",
            "modify",
            "display",
            "delete",
            "add"
        };

        for (const auto &m: schCmds) {
            if (lowerTokens[0] == m) return true;
        }
        return false;
    }
}

CommandResult Engine::execute(const std::string &rawInput) {
    std::vector<std::string> tokens = tokenize(rawInput);

    if (tokens.empty()) {
        return CommandResult{"", false, false};
    }
    std::vector<std::string> lowerd;
    for (const auto &token: tokens) {
        lowerd.push_back(lowerit(token));
    }
    if (lowerd[0] == "quit" || lowerd[0] == "exit") {
        return CommandResult{"Byeeeeeee", false, true};
    }
    if (lowerd[0] == "help") {
        return {
            "Processes (lower PRI value = higher priority):\n"
            "  add process <at> <bt> [pri]\n"
            "  delete process <pid>\n"
            "  modify process <pid> <at> <bt> [pri]\n"
            "  display processes\n"
            "  reset processes\n"
            "Scheduling:\n"
            "  run <fcfs|sjf|srtf|priority|priority-p|rr <quantum>>\n"
            "  compare [quantum]\n"
            "Memory Allocation (Bonus):\n"
            "  add block <size>\n"
            "  add request <size>\n"
            "  run <firstfit|bestfit|worstfit>\n"
            "  display memory\n"
            "  reset memory\n"
            "General:\n"
            "  help, exit, quit",
            false, false
        };
    }

    if (isMemory(lowerd)) {
        return memory_.handle(tokens);
    }
    if (isScheduler(lowerd)) {
        return scheduler_.handle(tokens);
    }
    return {"[ERROR] Unknown command", true, false};
}
