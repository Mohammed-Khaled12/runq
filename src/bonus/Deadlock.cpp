
// DeadlockManager.cpp 

#include "DeadlockManager.h"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <numeric>
#include <sstream>

using namespace std;


string DeadlockManager::toLower(string s) {
    transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(tolower(c)); });
    return s;
}

string DeadlockManager::toUpper(string s) {
    transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(toupper(c)); });
    return s;
}

string DeadlockManager::stripTrailingNewline(string s) {
    while (!s.empty() && s.back() == '\n') s.pop_back();
    return s;
}

bool DeadlockManager::parseNonNegativeInt(const string& s, int& out) {
    if (s.empty()) return false;
    try {
        size_t pos = 0;
        long long val = stoll(s, &pos);
        if (pos != s.size() || val < 0 || val > kMaxValue) return false;
        out = static_cast<int>(val);
        return true;
    } catch (...) {
        return false;
    }
}

// Parses every token as a non-negative integer (one shared helper instead of 4 copies).
bool DeadlockManager::parseIntList(const vector<string>& tokens, vector<int>& out) {
    out.clear();
    for (const auto& t : tokens) {
        int v = 0;
        if (!parseNonNegativeInt(t, v)) return false;
        out.push_back(v);
    }
    return true;
}

vector<string> DeadlockManager::tail(const vector<string>& t, size_t from) {
    return vector<string>(t.begin() + static_cast<ptrdiff_t>(from), t.end());
}

// Parses "<alloc...> | <max...>" starting at tokens[start].
bool DeadlockManager::parseAllocMax(const vector<string>& tokens, size_t start,
                                    vector<int>& alloc, vector<int>& maxN,
                                    string& err) {
    const string syntax = "[ERROR] Syntax: <alloc...> | <max...>  (spaces around the '|')";
    if (start > tokens.size()) { err = syntax; return false; }
    auto bar = find(tokens.begin() + static_cast<ptrdiff_t>(start), tokens.end(), "|");
    if (bar == tokens.end()) { err = syntax; return false; }

    const vector<string> a(tokens.begin() + static_cast<ptrdiff_t>(start), bar);
    const vector<string> m(bar + 1, tokens.end());
    if (a.empty() || m.empty()) { err = syntax; return false; }
    if (!parseIntList(a, alloc)) {
        err = "[ERROR] Allocation values must be integers from 0 to " + to_string(kMaxValue) + ".";
        return false;
    }
    if (!parseIntList(m, maxN)) {
        err = "[ERROR] Max values must be integers from 0 to " + to_string(kMaxValue) + ".";
        return false;
    }
    return true;
}

bool DeadlockManager::isLessOrEqual(const vector<int>& a, const vector<int>& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (a[i] > b[i]) return false;
    }
    return true;
}

string DeadlockManager::vecToString(const vector<int>& v) {
    ostringstream oss;
    for (size_t i = 0; i < v.size(); ++i) {
        if (i > 0) oss << ' ';
        oss << v[i];
    }
    return oss.str();
}

string DeadlockManager::joinNames(const vector<string>& names, const string& sep) {
    string out;
    for (size_t i = 0; i < names.size(); ++i) {
        if (i > 0) out += sep;
        out += names[i];
    }
    return out;
}

// Boxed table whose column widths adapt to the longest cell (no more broken alignment).
string DeadlockManager::renderTable(const vector<string>& headers,
                                         const vector<vector<string>>& rows) {
    vector<size_t> w(headers.size());
    for (size_t c = 0; c < headers.size(); ++c) w[c] = headers[c].size();
    for (const auto& row : rows) {
        for (size_t c = 0; c < headers.size() && c < row.size(); ++c) {
            w[c] = max(w[c], row[c].size());
        }
    }

    string border = "+";
    for (size_t c = 0; c < w.size(); ++c) border += string(w[c] + 2, '-') + "+";
    border += "\n";

    ostringstream oss;
    auto line = [&](const vector<string>& cells) {
        oss << "|";
        for (size_t c = 0; c < w.size(); ++c) {
            oss << ' ' << left << setw(static_cast<int>(w[c]))
                << (c < cells.size() ? cells[c] : string()) << " |";
        }
        oss << "\n";
    };

    oss << border;
    line(headers);
    oss << border;
    for (const auto& row : rows) line(row);
    oss << border;
    return oss.str();
}

int DeadlockManager::findProcessIndex(const string& pid) const {
    const string key = toUpper(pid);   // 'p1' works like 'P1'
    for (size_t i = 0; i < processes_.size(); ++i) {
        if (processes_[i].id == key) return static_cast<int>(i);
    }
    return -1;
}

// ---------------------------------------------------------------- command routing

bool DeadlockManager::canHandle(const vector<string>& t) const {
    if (t.size() < 2) return false;
    const string a = toLower(t[0]);
    const string b = toLower(t[1]);
    if (a == "set") return b == "resources" || b == "request";
    if (a == "add" || a == "delete" || a == "modify") return b == "dl_process";
    if (a == "display" || a == "detect" || a == "reset") return b == "deadlock";
    if (a == "check") return b == "safe";
    if (a == "request") return true;   // request <pid> <r1 r2 ...>
    return false;
}

string DeadlockManager::handleCommand(const vector<string>& tokens) {
    if (tokens.empty()) return "";
    const string a = toLower(tokens[0]);
    const string b = tokens.size() > 1 ? toLower(tokens[1]) : string();
    const string valuesMsg = "integers from 0 to " + to_string(kMaxValue) + ".";

    // set resources <r1> <r2> ...
    if (a == "set" && b == "resources") {
        if (tokens.size() < 3) return "[ERROR] Syntax: set resources <r1> <r2> ...";
        vector<int> res;
        if (!parseIntList(tail(tokens, 2), res)) return "[ERROR] Resource counts must be " + valuesMsg;
        return setResources(res);
    }

    // set request <pid> <r1> <r2> ...
    if (a == "set" && b == "request") {
        if (tokens.size() < 4) return "[ERROR] Syntax: set request <pid> <r1> <r2> ...";
        vector<int> req;
        if (!parseIntList(tail(tokens, 3), req)) return "[ERROR] Request values must be " + valuesMsg;
        return setRequest(tokens[2], req);
    }

    // request <pid> <r1> <r2> ...   (Banker's resource-request algorithm)
    if (a == "request") {
        if (tokens.size() < 3) return "[ERROR] Syntax: request <pid> <r1> <r2> ...";
        vector<int> req;
        if (!parseIntList(tail(tokens, 2), req)) return "[ERROR] Request values must be " + valuesMsg;
        return requestResources(tokens[1], req);
    }

    // add dl_process <alloc...> | <max...>
    if (a == "add" && b == "dl_process") {
        vector<int> alloc, maxN;
        string err;
        if (!parseAllocMax(tokens, 2, alloc, maxN, err)) return err;
        return addProcess(alloc, maxN);
    }

    // modify dl_process <pid> <alloc...> | <max...>
    if (a == "modify" && b == "dl_process") {
        if (tokens.size() < 4) return "[ERROR] Syntax: modify dl_process <pid> <alloc...> | <max...>";
        vector<int> alloc, maxN;
        string err;
        if (!parseAllocMax(tokens, 3, alloc, maxN, err)) return err;
        return modifyProcess(tokens[2], alloc, maxN);
    }

    // delete dl_process <pid>
    if (a == "delete" && b == "dl_process") {
        if (tokens.size() != 3) return "[ERROR] Syntax: delete dl_process <pid>";
        return deleteProcess(tokens[2]);
    }

    if (tokens.size() == 2 && a == "display" && b == "deadlock") return displayState();
    if (tokens.size() == 3 && a == "check" && b == "safe" && toLower(tokens[2]) == "state")
        return checkSafeState();
    if (tokens.size() == 2 && a == "detect" && b == "deadlock") return detectDeadlock();
    if (tokens.size() == 2 && a == "reset" && b == "deadlock") return reset();

    return "[ERROR] Unknown deadlock command. Use: set resources ..., "
           "add dl_process <alloc...> | <max...>, modify dl_process <pid> <alloc...> | <max...>, "
           "delete dl_process <pid>, request <pid> <r...>, set request <pid> <r...>, "
           "display deadlock, check safe state, detect deadlock, reset deadlock.";
}

// ---------------------------------------------------------------- data entry

string DeadlockManager::setResources(const vector<int>& available) {
    if (available.empty()) return "[ERROR] Provide at least one resource type.";
    if (available.size() > kMaxResourceTypes) {
        return "[ERROR] At most " + to_string(kMaxResourceTypes) + " resource types are supported.";
    }
    const size_t cleared = processes_.size();
    available_ = available;
    processes_.clear();   // vector dimensions must always match the resource count
    nextPid_ = 0;

    string msg = "[OK] Available resources set to (" + vecToString(available_) + ")";
    if (cleared > 0) {
        msg += " - " + to_string(cleared) + " existing process(es) were cleared.";
    }
    return msg;
}

bool DeadlockManager::buildNeed(const vector<int>& alloc, const vector<int>& maxN,
                                vector<int>& need, string& err) const {
    if (available_.empty()) {
        err = "[ERROR] Set resources first using 'set resources <r1> <r2> ...'.";
        return false;
    }
    const size_t m = available_.size();
    if (alloc.size() != m || maxN.size() != m) {
        err = "[ERROR] Allocation and Max vectors must each have " + to_string(m) + " values.";
        return false;
    }
    need.assign(m, 0);
    for (size_t j = 0; j < m; ++j) {
        if (alloc[j] > maxN[j]) {
            err = "[ERROR] Allocation cannot exceed Max for resource R" + to_string(j) + ".";
            return false;
        }
        need[j] = maxN[j] - alloc[j];
    }
    return true;
}

string DeadlockManager::addProcess(const vector<int>& allocation,
                                        const vector<int>& maxNeed) {
    vector<int> need;
    string err;
    if (!buildNeed(allocation, maxNeed, need, err)) return err;
    if (processes_.size() >= kMaxProcesses) {
        return "[ERROR] At most " + to_string(kMaxProcesses) + " processes are supported.";
    }

    DeadlockProcess p;
    p.id = "P" + to_string(nextPid_++);
    p.allocation = allocation;
    p.maxNeed = maxNeed;
    p.need = need;
    p.request.assign(available_.size(), 0);
    processes_.push_back(p);

    return "[OK] Added " + p.id + " | Alloc: (" + vecToString(allocation) +
           ") | Max: (" + vecToString(maxNeed) + ") | Need: (" + vecToString(need) + ")";
}

string DeadlockManager::deleteProcess(const string& pid) {
    const int idx = findProcessIndex(pid);
    if (idx == -1) return "[ERROR] Process '" + pid + "' not found.";
    const string id = processes_[static_cast<size_t>(idx)].id;
    processes_.erase(processes_.begin() + idx);   // IDs are not reused
    return "[OK] Process " + id + " deleted.";
}

string DeadlockManager::modifyProcess(const string& pid,
                                           const vector<int>& allocation,
                                           const vector<int>& maxNeed) {
    const int idx = findProcessIndex(pid);
    if (idx == -1) return "[ERROR] Process '" + pid + "' not found.";
    vector<int> need;
    string err;
    if (!buildNeed(allocation, maxNeed, need, err)) return err;

    DeadlockProcess& p = processes_[static_cast<size_t>(idx)];
    p.allocation = allocation;
    p.maxNeed = maxNeed;
    p.need = need;
    return "[OK] Modified " + p.id + " | Alloc: (" + vecToString(allocation) +
           ") | Max: (" + vecToString(maxNeed) + ") | Need: (" + vecToString(need) + ")";
}

string DeadlockManager::setRequest(const string& pid, const vector<int>& request) {
    const int idx = findProcessIndex(pid);
    if (idx == -1) return "[ERROR] Process '" + pid + "' not found.";
    if (request.size() != available_.size()) {
        return "[ERROR] Request vector must have " + to_string(available_.size()) + " values.";
    }
    DeadlockProcess& p = processes_[static_cast<size_t>(idx)];
    p.request = request;
    p.requestSet = true;
    return "[OK] Request for " + p.id + " set to (" + vecToString(request) + ")";
}

// ---------------------------------------------------------------- algorithms

// Banker's safety algorithm. Pure logic: no printing, never modifies the state.
// Scan order: repeated passes over P0..Pn-1 (continuing the pass after each hit), which
// gives the textbook answer P1, P3, P4, P0, P2 for the classic example.
DeadlockManager::SafetyResult DeadlockManager::runSafetyAlgorithm() const {
    SafetyResult r;
    const size_t n = processes_.size();
    vector<int> work = available_;
    vector<bool> finish(n, false);

    size_t done = 0;
    bool progress = true;
    while (done < n && progress) {
        progress = false;
        for (size_t i = 0; i < n; ++i) {
            if (finish[i] || !isLessOrEqual(processes_[i].need, work)) continue;

            SafetyStep step;
            step.pid = processes_[i].id;
            step.need = processes_[i].need;
            step.workBefore = work;
            for (size_t j = 0; j < work.size(); ++j) work[j] += processes_[i].allocation[j];
            step.workAfter = work;

            finish[i] = true;
            ++done;
            progress = true;
            r.steps.push_back(step);
        }
    }

    r.safe = (done == n);
    r.finalWork = work;
    for (size_t i = 0; i < n; ++i) {
        if (!finish[i]) r.stuck.push_back(processes_[i].id);
    }
    return r;
}

string DeadlockManager::requestResources(const string& pid,
                                              const vector<int>& req) {
    if (available_.empty() || processes_.empty()) {
        return "[ERROR] Define resources and at least one process first.";
    }
    const int idx = findProcessIndex(pid);
    if (idx == -1) return "[ERROR] Process '" + pid + "' not found.";
    if (req.size() != available_.size()) {
        return "[ERROR] Request vector must have " + to_string(available_.size()) + " values.";
    }
    DeadlockProcess& p = processes_[static_cast<size_t>(idx)];

    // Step 1: request must not exceed the process's declared remaining Need
    if (!isLessOrEqual(req, p.need)) {
        return "[DENIED] " + p.id + " requested (" + vecToString(req) +
               ") which exceeds its declared Need (" + vecToString(p.need) + ").";
    }
    // Step 2: resources must be available right now, otherwise the process waits
    if (!isLessOrEqual(req, available_)) {
        return "[WAIT] Not enough resources available (" + vecToString(available_) + "); " +
               p.id + " must wait.";
    }

    // Step 3: pretend to grant, then run the safety algorithm
    for (size_t j = 0; j < req.size(); ++j) {
        available_[j] -= req[j];
        p.allocation[j] += req[j];
        p.need[j] -= req[j];
    }
    const SafetyResult res = runSafetyAlgorithm();
    if (res.safe) {
        vector<string> seq;
        for (const auto& s : res.steps) seq.push_back(s.pid);
        return "[OK] Request (" + vecToString(req) + ") granted to " + p.id +
               ". System stays safe. Safe sequence: " + joinNames(seq, " -> ");
    }

    // Unsafe: roll everything back
    for (size_t j = 0; j < req.size(); ++j) {
        available_[j] += req[j];
        p.allocation[j] -= req[j];
        p.need[j] += req[j];
    }
    return "[DENIED] Granting (" + vecToString(req) + ") to " + p.id +
           " would lead to an UNSAFE state; " + p.id + " must wait.";
}

// ---------------------------------------------------------------- output

string DeadlockManager::displayState() const {
    if (available_.empty()) {
        return "[ERROR] No deadlock data defined. Use 'set resources <r1> <r2> ...'.";
    }
    ostringstream oss;
    oss << "Available Resources: (" << vecToString(available_) << ")\n";

    if (processes_.empty()) {
        oss << "(no processes added yet)";
        return oss.str();
    }

    vector<vector<string>> rows;
    for (const auto& p : processes_) {
        rows.push_back({p.id, vecToString(p.allocation), vecToString(p.maxNeed),
                        vecToString(p.need), vecToString(p.request)});
    }
    oss << renderTable({"PID", "Allocation", "Max", "Need", "Request"}, rows);
    return stripTrailingNewline(oss.str());
}

string DeadlockManager::checkSafeState() const {
    if (available_.empty() || processes_.empty()) {
        return "[ERROR] Define resources and at least one process first.";
    }
    const SafetyResult r = runSafetyAlgorithm();

    ostringstream oss;
    oss << "Safety Check (Banker's Algorithm)\n";
    oss << "Available (initial Work): (" << vecToString(available_) << ")\n";

    if (!r.steps.empty()) {
        vector<vector<string>> rows;
        int stepNo = 1;
        for (const auto& s : r.steps) {
            rows.push_back({to_string(stepNo++), s.pid, vecToString(s.need),
                            vecToString(s.workBefore), vecToString(s.workAfter)});
        }
        oss << renderTable({"Step", "Process", "Need", "Work Before", "Work After"}, rows);
    }

    if (r.safe) {
        vector<string> seq;
        for (const auto& s : r.steps) seq.push_back(s.pid);
        oss << "[SAFE] System is in a safe state.\n"
            << "Safe Sequence: " << joinNames(seq, " -> ") << "\n"
            << "Final Work Vector: (" << vecToString(r.finalWork) << ")";
    } else {
        oss << "[UNSAFE] No safe sequence exists - a deadlock could occur.\n"
            << "Processes that cannot finish: " << joinNames(r.stuck, ", ");
    }
    return oss.str();
}

string DeadlockManager::detectDeadlock() const {
    if (available_.empty() || processes_.empty()) {
        return "[ERROR] Define resources and at least one process first.";
    }

    ostringstream oss;

    // Warn about processes whose request was never set (they count as requesting nothing)
    vector<string> unset;
    for (const auto& p : processes_) {
        if (!p.requestSet) unset.push_back(p.id);
    }
    if (!unset.empty()) {
        oss << "[WARN] No request set for: " << joinNames(unset, ", ")
            << " - assumed to be requesting nothing. Use 'set request <pid> <r...>'.\n";
    }

    const size_t n = processes_.size();
    vector<int> work = available_;
    vector<bool> finish(n, false);

    // A process holding nothing cannot be part of a deadlock
    for (size_t i = 0; i < n; ++i) {
        const int sumAlloc = accumulate(processes_[i].allocation.begin(),
                                             processes_[i].allocation.end(), 0);
        if (sumAlloc == 0) finish[i] = true;
    }

    bool progress = true;
    while (progress) {
        progress = false;
        for (size_t i = 0; i < n; ++i) {
            if (!finish[i] && isLessOrEqual(processes_[i].request, work)) {
                for (size_t j = 0; j < work.size(); ++j) work[j] += processes_[i].allocation[j];
                finish[i] = true;
                progress = true;
            }
        }
    }

    vector<string> deadlocked;
    for (size_t i = 0; i < n; ++i) {
        if (!finish[i]) deadlocked.push_back(processes_[i].id);
    }

    if (deadlocked.empty()) {
        oss << "[OK] No deadlock detected. All processes can finish.";
    } else {
        oss << "[DEADLOCK DETECTED] Deadlocked processes: " << joinNames(deadlocked, ", ");
    }
    return oss.str();
}

string DeadlockManager::reset() {
    available_.clear();
    processes_.clear();
    nextPid_ = 0;
    return "[OK] Deadlock state cleared.";
}
