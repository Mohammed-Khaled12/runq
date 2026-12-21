#include "Engine.h"
#include <algorithm>
#include <cctype>
#include <sstream>
#include <vector>

namespace {
std::vector<std::string> tokenize(const std::string& s) {
    std::istringstream iss(s);
    std::vector<std::string> out;
    for (std::string w; iss >> w;) out.push_back(w);
    return out;
}

std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

bool isMemoryCmd(const std::vector<std::string>& t) {
    if (t.size() < 2) return false;
    return (t[0] == "add" && (t[1] == "block" || t[1] == "request")) ||
           ((t[0] == "display" || t[0] == "reset") && t[1] == "memory") ||
           (t[0] == "run" && (t[1] == "firstfit" || t[1] == "bestfit" || t[1] == "worstfit"));
}

bool isSchedulerCmd(const std::vector<std::string>& t) {
    const auto& c = t[0];
    return c == "add" || c == "delete" || c == "modify" ||
           c == "display" || c == "run" || c == "compare" || c == "reset";
}
} // namespace

CommandResult Engine::execute(const std::string& rawInput) {
    auto tokens = tokenize(rawInput);
    if (tokens.empty()) return {"", false, false};

    std::vector<std::string> lower;
    for (const auto& t : tokens) lower.push_back(toLower(t));

    if (lower[0] == "exit" || lower[0] == "quit") return {"Bye.", false, true};
    if (lower[0] == "help") {
        return {"Core: add process <at> <bt> [pri], delete process <pid>, "
                "modify process <pid> <at> <bt> [pri], display processes, "
                "run <FCFS|SJF|SRTF|Priority [np|p]|RR <q>>, compare [q]\n"
                "Bonus: add block <size>, add request <size>, "
                "run <FirstFit|BestFit|WorstFit>, display memory\n"
                "General: help, clear, exit", false, false};
    }
    if (isMemoryCmd(lower)) return memory_.handle(tokens);
    if (isSchedulerCmd(lower)) return scheduler_.handle(tokens);

    return {"[ERROR] Unknown command: " + rawInput, true, false};
}
