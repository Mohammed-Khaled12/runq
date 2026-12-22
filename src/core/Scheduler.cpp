#include "core/Scheduler.h"
#include <sstream>
#include <string>
#include <vector>

namespace {
    std::string lowerit(std::string s) {
        for (char &c: s) {
            if (c >= 'A' && c <= 'Z') {
                c += 'a' - 'A';
            }
        }
        return s;
    }

    bool parseInt(const std::string &s, int &out) {
        try {
            std::size_t pos = 0;
            int val = std::stoi(s, &pos);
            if (pos == s.size()) {
                out = val;
                return true;
            }
            return false;
        } catch (...) {
            return false;
        }
    }

    bool parsePid(const std::string &s, int &out) {
        if (s.size() < 2) return false;
        if (s[0] != 'p' && s[0] != 'P') return false;
        if (s[1] < '0' || s[1] > '9') return false;

        int val = 0;
        if (!parseInt(s.substr(1), val)) return false;
        if (val < 1) return false;

        out = val;
        return true;
    }
}


CommandResult Scheduler::handle(const std::vector<std::string> &tokens) {
    if (tokens.empty()) {
        return CommandResult{"[ERROR] Empty command", true, false};
    }

    std::string op = lowerit(tokens[0]);
    if (op == "add") {
        return hAdd(tokens);
    }
    if (op == "delete") {
        return hDel(tokens);
    }
    if (op == "modify") {
        return hMod(tokens);
    }
    if (op == "display") {
        return hDis(tokens);
    }
    if (op == "reset") {
        return hReset(tokens);
    }
    if (op == "compare") {
        return hCom(tokens);
    }
    if (op == "run") {
        return hRun(tokens);
    }
    return CommandResult{"[ERROR] Unknown scheduler command", true, false};
}

// add process at bt priority
CommandResult Scheduler::hAdd(const std::vector<std::string> &tokens) {
    if (tokens.size() < 4 || tokens.size() > 5 || lowerit(tokens[1]) != "process") {
        return CommandResult{"[ERROR] Try: add process <at> <bt> [pri]", true, false};
    }

    int at = 0;
    int bt = 0;
    if (!parseInt(tokens[2], at) || !parseInt(tokens[3], bt)) {
        return {"[ERROR] AT and BT must be valid integers", true, false};
    }
    int pri = 0;
    if (tokens.size() == 5) {
        if (!parseInt(tokens[4], pri)) {
            return {"[ERROR] Priority must be a valid integer", true, false};
        }
    }
    if (at < 0) {
        return {"[ERROR] Arrival time must be >= 0", true, false};
    }
    if (bt <= 0) {
        return {"[ERROR] Burst time must be > 0", true, false};
    }
    if (pri < 0) {
        return {"[ERROR] Priority must be >= 0", true, false};
    }

    const int id = nextId_++;
    Process p{};
    p.id = id;
    p.arrivalTime = at;
    p.burstTime = bt;
    p.priority = pri;
    processes_.push_back(p);

    std::ostringstream oss;
    oss << "Added P" << id << " (AT=" << at << ", BT=" << bt << ", PRI=" << pri << ")";
    return {oss.str(), false, false};
}

// reset processes
CommandResult Scheduler::hReset(const std::vector<std::string> &tokens) {
    if (tokens.size() != 2 || lowerit(tokens[1]) != "processes") {
        return {"[ERROR] Try: reset processes", true, false};
    }
    processes_.clear();
    nextId_ = 1;
    return CommandResult{"processes Reset Successfully", false, false};
}

// display processes
CommandResult Scheduler::hDis(const std::vector<std::string> &tokens) const {
    if (tokens.size() != 2 || lowerit(tokens[1]) != "processes") {
        return {"[ERROR] Try: display processes", true, false};
    }
    if (processes_.empty()) {
        return {"Nooo Processes ya bro", false, false};
    }
    std::ostringstream oss;
    for (const auto &p: processes_) {
        oss << 'P' << p.id << "  AT=" << p.arrivalTime << "  BT=" << p.burstTime << "  PRI=" << p.priority << "\n";
    }
    return {oss.str(), false, false};
}

// delete process <pid>
CommandResult Scheduler::hDel(const std::vector<std::string> &tokens) {
    if (tokens.size() != 3 || lowerit(tokens[1]) != "process") {
        return {"[ERROR] Try: delete process <pid>", true, false};
    }
    int pid = 0;
    if (!parsePid(tokens[2], pid)) {
        return {"[ERROR] Invalid PID, expected P1 ...", true, false};
    }
    for (std::size_t i = 0; i < processes_.size(); ++i) {
        if (processes_[i].id == pid) {
            processes_.erase(processes_.begin() + i);
            return {"Deleted P" + std::to_string(pid), false, false};
        }
    }
    return {"[ERROR] Process P" + std::to_string(pid) + " not found", true, false};
}

// modify process <pid> <at> <bt> [pri]
CommandResult Scheduler::hMod(const std::vector<std::string> &tokens) {
    if (tokens.size() < 5 || tokens.size() > 6 || lowerit(tokens[1]) != "process") {
        return {"[ERROR] Try: modify process <pid> <at> <bt> [pri]", true, false};
    }

    int pid = 0;
    if (!parsePid(tokens[2], pid)) {
        return {"[ERROR] Invalid PID, expected P1 ...", true, false};
    }

    int at = 0;
    int bt = 0;
    if (!parseInt(tokens[3], at) || !parseInt(tokens[4], bt)) {
        return {"[ERROR] AT and BT must be valid integers", true, false};
    }

    int pri = 0;
    const bool hasPri = (tokens.size() == 6);
    if (hasPri && !parseInt(tokens[5], pri)) {
        return {"[ERROR] Priority must be a valid integer", true, false};
    }

    if (at < 0) {
        return {"[ERROR] Arrival time must be >= 0", true, false};
    }
    if (bt <= 0) {
        return {"[ERROR] Burst time must be > 0", true, false};
    }
    if (hasPri && pri < 0) {
        return {"[ERROR] Priority must be >= 0", true, false};
    }

    for (auto &p: processes_) {
        if (p.id == pid) {
            p.arrivalTime = at;
            p.burstTime = bt;
            if (hasPri) {
                p.priority = pri;
            }
            std::ostringstream oss;
            oss << "Modified P" << pid << " (AT=" << at << ", BT=" << bt << ", PRI=" << p.priority << ")";
            return {oss.str(), false, false};
        }
    }

    return {"[ERROR] Process P" + std::to_string(pid) + " not found", true, false};
}

CommandResult Scheduler::hRun(const std::vector<std::string> &) const {
    return {"[TODO] run not implemented yet", false, false};
}

CommandResult Scheduler::hCom(const std::vector<std::string> &) const {
    return {"[TODO] compare not implemented yet", false, false};
}
