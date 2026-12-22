#include "core/Scheduler.h"
#include "core/Formatter.h"
#include <algorithm>
#include <iomanip>
#include <queue>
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

    void pushSeg(std::vector<GanttSegment> &segs, const std::string &label, int start, int end) {
        if (end <= start) return;

        if (!segs.empty() && segs.back().label == label && segs.back().end == start) {
            segs.back().end = end;
            return;
        }

        segs.push_back({label, start, end});
    }

    void finalizeResult(ScheduleResult &res) {
        res.avgWaitingTime = 0.0;
        res.avgTurnaroundTime = 0.0;
        res.makespan = 0;
        res.contextSwitches = 0;

        if (!res.metrics.empty()) {
            long long totalWT = 0;
            long long totalTAT = 0;
            for (const auto &m: res.metrics) {
                totalWT += m.waitingTime;
                totalTAT += m.turnaroundTime;
            }
            const auto count = static_cast<double>(res.metrics.size());
            res.avgWaitingTime = static_cast<double>(totalWT) / count;
            res.avgTurnaroundTime = static_cast<double>(totalTAT) / count;
        }

        if (!res.segments.empty()) {
            res.makespan = res.segments.back().end;
        }

        std::string prevProc;
        for (const auto &seg: res.segments) {
            if (seg.label == "IDLE") continue;
            if (!prevProc.empty() && prevProc != seg.label) {
                ++res.contextSwitches;
            }
            prevProc = seg.label;
        }
    }

    ScheduleResult runFCFS(const std::vector<Process> &procs) {
        const int n = static_cast<int>(procs.size());
        std::vector<int> order(n);
        for (int i = 0; i < n; ++i) {
            order[i] = i;
        }
        std::sort(order.begin(), order.end(), [&procs](int a, int b) {
            if (procs[a].arrivalTime != procs[b].arrivalTime) {
                return procs[a].arrivalTime < procs[b].arrivalTime;
            }
            return procs[a].id < procs[b].id;
        });

        ScheduleResult res;
        res.algorithmName = "FCFS";
        res.metrics.resize(n);
        int t = 0;

        for (int idx: order) {
            const auto &p = procs[idx];
            if (t < p.arrivalTime) {
                pushSeg(res.segments, "IDLE", t, p.arrivalTime);
                t = p.arrivalTime;
            }

            pushSeg(res.segments, p.pid(), t, t + p.burstTime);
            t += p.burstTime;

            const int ct = t;
            const int tat = ct - p.arrivalTime;
            const int wt = tat - p.burstTime;
            res.metrics[idx] = {p.pid(), p.arrivalTime, p.burstTime, ct, tat, wt};
        }

        finalizeResult(res);
        return res;
    }

    ScheduleResult runSJF(const std::vector<Process> &procs) {
        const int n = static_cast<int>(procs.size());
        std::vector<bool> done(n, false);

        ScheduleResult res;
        res.algorithmName = "SJF (Non-Preemptive)";
        res.metrics.resize(n);

        int t = 0;
        int completed = 0;

        while (completed < n) {
            int best = -1;
            for (int i = 0; i < n; ++i) {
                if (done[i] || procs[i].arrivalTime > t) continue;
                if (best == -1 ||
                    procs[i].burstTime < procs[best].burstTime ||
                    (procs[i].burstTime == procs[best].burstTime &&
                     procs[i].arrivalTime < procs[best].arrivalTime) ||
                    (procs[i].burstTime == procs[best].burstTime &&
                     procs[i].arrivalTime == procs[best].arrivalTime &&
                     procs[i].id < procs[best].id)) {
                    best = i;
                }
            }

            if (best == -1) {
                int nextAT = 0;
                bool first = true;
                for (int i = 0; i < n; ++i) {
                    if (!done[i] && (first || procs[i].arrivalTime < nextAT)) {
                        nextAT = procs[i].arrivalTime;
                        first = false;
                    }
                }
                pushSeg(res.segments, "IDLE", t, nextAT);
                t = nextAT;
                continue;
            }

            const auto &p = procs[best];
            pushSeg(res.segments, p.pid(), t, t + p.burstTime);
            t += p.burstTime;
            done[best] = true;
            ++completed;

            const int ct = t;
            const int tat = ct - p.arrivalTime;
            const int wt = tat - p.burstTime;
            res.metrics[best] = {p.pid(), p.arrivalTime, p.burstTime, ct, tat, wt};
        }

        finalizeResult(res);
        return res;
    }

    ScheduleResult runSRTF(const std::vector<Process> &procs) {
        const int n = static_cast<int>(procs.size());
        std::vector<int> rem(n);
        for (int i = 0; i < n; ++i) {
            rem[i] = procs[i].burstTime;
        }

        ScheduleResult res;
        res.algorithmName = "SRTF";
        res.metrics.resize(n);

        int t = 0;
        int completed = 0;

        while (completed < n) {
            int best = -1;
            for (int i = 0; i < n; ++i) {
                if (rem[i] == 0 || procs[i].arrivalTime > t) continue;
                if (best == -1 ||
                    rem[i] < rem[best] ||
                    (rem[i] == rem[best] && procs[i].arrivalTime < procs[best].arrivalTime) ||
                    (rem[i] == rem[best] && procs[i].arrivalTime == procs[best].arrivalTime &&
                     procs[i].id < procs[best].id)) {
                    best = i;
                }
            }

            if (best == -1) {
                int nextAT = 0;
                bool first = true;
                for (int i = 0; i < n; ++i) {
                    if (rem[i] > 0 && (first || procs[i].arrivalTime < nextAT)) {
                        nextAT = procs[i].arrivalTime;
                        first = false;
                    }
                }
                pushSeg(res.segments, "IDLE", t, nextAT);
                t = nextAT;
                continue;
            }

            const auto &p = procs[best];
            pushSeg(res.segments, p.pid(), t, t + 1);
            --rem[best];
            ++t;

            if (rem[best] == 0) {
                ++completed;
                const int ct = t;
                const int tat = ct - p.arrivalTime;
                const int wt = tat - p.burstTime;
                res.metrics[best] = {p.pid(), p.arrivalTime, p.burstTime, ct, tat, wt};
            }
        }

        finalizeResult(res);
        return res;
    }

    ScheduleResult runPriority(const std::vector<Process> &procs) {
        const int n = static_cast<int>(procs.size());
        std::vector<bool> done(n, false);

        ScheduleResult res;
        res.algorithmName = "Priority (Non-Preemptive)";
        res.metrics.resize(n);

        int t = 0;
        int completed = 0;

        while (completed < n) {
            int best = -1;
            for (int i = 0; i < n; ++i) {
                if (done[i] || procs[i].arrivalTime > t) continue;
                if (best == -1 ||
                    procs[i].priority < procs[best].priority ||
                    (procs[i].priority == procs[best].priority &&
                     procs[i].arrivalTime < procs[best].arrivalTime) ||
                    (procs[i].priority == procs[best].priority &&
                     procs[i].arrivalTime == procs[best].arrivalTime &&
                     procs[i].id < procs[best].id)) {
                    best = i;
                }
            }

            if (best == -1) {
                int nextAT = 0;
                bool first = true;
                for (int i = 0; i < n; ++i) {
                    if (!done[i] && (first || procs[i].arrivalTime < nextAT)) {
                        nextAT = procs[i].arrivalTime;
                        first = false;
                    }
                }
                pushSeg(res.segments, "IDLE", t, nextAT);
                t = nextAT;
                continue;
            }

            const auto &p = procs[best];
            pushSeg(res.segments, p.pid(), t, t + p.burstTime);
            t += p.burstTime;
            done[best] = true;
            ++completed;

            const int ct = t;
            const int tat = ct - p.arrivalTime;
            const int wt = tat - p.burstTime;
            res.metrics[best] = {p.pid(), p.arrivalTime, p.burstTime, ct, tat, wt};
        }

        finalizeResult(res);
        return res;
    }

    ScheduleResult runPriorityP(const std::vector<Process> &procs) {
        const int n = static_cast<int>(procs.size());
        std::vector<int> rem(n);
        for (int i = 0; i < n; ++i) {
            rem[i] = procs[i].burstTime;
        }

        ScheduleResult res;
        res.algorithmName = "Priority (Preemptive)";
        res.metrics.resize(n);

        int t = 0;
        int completed = 0;

        while (completed < n) {
            int best = -1;
            for (int i = 0; i < n; ++i) {
                if (rem[i] == 0 || procs[i].arrivalTime > t) continue;
                if (best == -1 ||
                    procs[i].priority < procs[best].priority ||
                    (procs[i].priority == procs[best].priority &&
                     procs[i].arrivalTime < procs[best].arrivalTime) ||
                    (procs[i].priority == procs[best].priority &&
                     procs[i].arrivalTime == procs[best].arrivalTime &&
                     procs[i].id < procs[best].id)) {
                    best = i;
                }
            }

            if (best == -1) {
                int nextAT = 0;
                bool first = true;
                for (int i = 0; i < n; ++i) {
                    if (rem[i] > 0 && (first || procs[i].arrivalTime < nextAT)) {
                        nextAT = procs[i].arrivalTime;
                        first = false;
                    }
                }
                pushSeg(res.segments, "IDLE", t, nextAT);
                t = nextAT;
                continue;
            }

            const auto &p = procs[best];
            pushSeg(res.segments, p.pid(), t, t + 1);
            --rem[best];
            ++t;

            if (rem[best] == 0) {
                ++completed;
                const int ct = t;
                const int tat = ct - p.arrivalTime;
                const int wt = tat - p.burstTime;
                res.metrics[best] = {p.pid(), p.arrivalTime, p.burstTime, ct, tat, wt};
            }
        }

        finalizeResult(res);
        return res;
    }

    ScheduleResult runRR(const std::vector<Process> &procs, int quantum) {
        const int n = static_cast<int>(procs.size());
        std::vector<int> order(n);
        std::vector<int> rem(n);
        for (int i = 0; i < n; ++i) {
            order[i] = i;
            rem[i] = procs[i].burstTime;
        }

        std::sort(order.begin(), order.end(), [&procs](int a, int b) {
            if (procs[a].arrivalTime != procs[b].arrivalTime) {
                return procs[a].arrivalTime < procs[b].arrivalTime;
            }
            return procs[a].id < procs[b].id;
        });

        ScheduleResult res;
        res.algorithmName = "RR (q=" + std::to_string(quantum) + ")";
        res.metrics.resize(n);

        std::queue<int> ready;
        int nextIdx = 0;
        int t = 0;
        int completed = 0;

        auto enqueueArrived = [&]() {
            while (nextIdx < n && procs[order[nextIdx]].arrivalTime <= t) {
                ready.push(order[nextIdx]);
                ++nextIdx;
            }
        };

        enqueueArrived();

        while (completed < n) {
            if (ready.empty()) {
                const int nextAT = procs[order[nextIdx]].arrivalTime;
                pushSeg(res.segments, "IDLE", t, nextAT);
                t = nextAT;
                enqueueArrived();
                continue;
            }

            const int idx = ready.front();
            ready.pop();

            const int slice = std::min(quantum, rem[idx]);
            pushSeg(res.segments, procs[idx].pid(), t, t + slice);
            t += slice;
            rem[idx] -= slice;
            enqueueArrived();

            if (rem[idx] > 0) {
                ready.push(idx);
            } else {
                ++completed;
                const auto &p = procs[idx];
                const int ct = t;
                const int tat = ct - p.arrivalTime;
                const int wt = tat - p.burstTime;
                res.metrics[idx] = {p.pid(), p.arrivalTime, p.burstTime, ct, tat, wt};
            }
        }

        finalizeResult(res);
        return res;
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

// display processes
CommandResult Scheduler::hDis(const std::vector<std::string> &tokens) const {
    if (tokens.size() != 2 || lowerit(tokens[1]) != "processes") {
        return {"[ERROR] Try: display processes", true, false};
    }
    if (processes_.empty()) {
        return {"Nooo Processes ya bro", false, false};
    }
    return {Formatter::processTable(processes_), false, false};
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

// reset processes
CommandResult Scheduler::hReset(const std::vector<std::string> &tokens) {
    if (tokens.size() != 2 || lowerit(tokens[1]) != "processes") {
        return {"[ERROR] Try: reset processes", true, false};
    }
    processes_.clear();
    nextId_ = 1;
    hasLastResult_ = false;
    lastResult_ = {};
    lastCompare_.clear();
    return {"Processes reset successfully.", false, false};
}

CommandResult Scheduler::hRun(const std::vector<std::string> &tokens) {
    if (tokens.size() < 2) {
        return {"[ERROR] Try: run <fcfs|sjf|srtf|priority|priority-p|rr <quantum>>", true, false};
    }
    if (processes_.empty()) {
        return {"[ERROR] No processes to schedule", true, false};
    }

    const std::string algo = lowerit(tokens[1]);
    ScheduleResult res;

    if (algo == "rr") {
        if (tokens.size() != 3) {
            return {"[ERROR] Try: run rr <quantum>", true, false};
        }
        int quantum = 0;
        if (!parseInt(tokens[2], quantum) || quantum <= 0) {
            return {"[ERROR] Quantum must be a positive integer (> 0)", true, false};
        }
        res = runRR(processes_, quantum);
    } else {
        if (tokens.size() != 2) {
            return {"[ERROR] Try: run <fcfs|sjf|srtf|priority|priority-p>", true, false};
        }
        if (algo == "fcfs") {
            res = runFCFS(processes_);
        } else if (algo == "sjf") {
            res = runSJF(processes_);
        } else if (algo == "srtf") {
            res = runSRTF(processes_);
        } else if (algo == "priority") {
            res = runPriority(processes_);
        } else if (algo == "priority-p") {
            res = runPriorityP(processes_);
        } else {
            return {"[ERROR] Unknown algorithm. Use: fcfs, sjf, srtf, priority, priority-p, rr <q>", true, false};
        }
    }

    lastResult_ = res;
    hasLastResult_ = true;
    return {Formatter::scheduleResult(res), false, false};
}

CommandResult Scheduler::hCom(const std::vector<std::string> &tokens) {
    if (tokens.size() > 2) {
        return {"[ERROR] Try: compare [quantum]", true, false};
    }
    if (processes_.empty()) {
        return {"[ERROR] No processes to compare", true, false};
    }

    bool includeRR = false;
    int quantum = 0;
    if (tokens.size() == 2) {
        if (!parseInt(tokens[1], quantum) || quantum <= 0) {
            return {"[ERROR] Quantum must be a positive integer (> 0)", true, false};
        }
        includeRR = true;
    }

    std::vector<ScheduleResult> results;
    results.push_back(runFCFS(processes_));
    results.push_back(runSJF(processes_));
    results.push_back(runSRTF(processes_));
    results.push_back(runPriority(processes_));
    results.push_back(runPriorityP(processes_));
    if (includeRR) {
        results.push_back(runRR(processes_, quantum));
    }

    lastCompare_ = results;

    std::ostringstream oss;
    oss << "=== Algorithm Comparison ===\n";
    oss << std::left
            << std::setw(27) << "Algorithm"
            << std::setw(10) << "Avg WT"
            << std::setw(11) << "Avg TAT"
            << std::setw(11) << "Makespan"
            << "CS\n";
    oss << std::string(62, '-') << '\n';

    oss << std::fixed << std::setprecision(2);
    for (const auto &r: results) {
        oss << std::left
                << std::setw(27) << r.algorithmName
                << std::setw(10) << r.avgWaitingTime
                << std::setw(11) << r.avgTurnaroundTime
                << std::setw(11) << r.makespan
                << r.contextSwitches << '\n';
    }

    if (!includeRR) {
        oss << "\nTip: use 'compare <quantum>' to include Round Robin.";
    }

    return {oss.str(), false, false};
}
