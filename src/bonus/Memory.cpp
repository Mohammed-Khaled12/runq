// MemoryManager.cpp - implementation of the memory allocation part.

#include "MemoryManager.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <iomanip>
#include <numeric>
#include <sstream>

using namespace std;

// ---------------------------------------------------------------- table helpers
namespace {

string tableBorder(const vector<int>& w) {
    string s = "+";
    for (int x : w) s += string(static_cast<size_t>(x) + 2, '-') + "+";
    return s + "\n";
}

string tableRow(const vector<string>& cells, const vector<int>& w) {
    ostringstream oss;
    oss << "|";
    for (size_t i = 0; i < cells.size(); ++i) {
        oss << ' ' << left << setw(w[i]) << cells[i] << " |";
    }
    return oss.str() + "\n";
}

string percent(double v) {
    ostringstream oss;
    oss << fixed << setprecision(1) << v << "%";
    return oss.str();
}

}  // namespace

// ---------------------------------------------------------------- small helpers

string MemoryManager::toLower(string s) {
    transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(tolower(c)); });
    return s;
}

string MemoryManager::toUpper(string s) {
    transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(toupper(c)); });
    return s;
}

string MemoryManager::stripTrailingNewline(string s) {
    while (!s.empty() && s.back() == '\n') s.pop_back();
    return s;
}

bool MemoryManager::parsePositiveInt(const string& s, int& out) {
    if (s.empty()) return false;
    try {
        size_t pos = 0;
        long long val = stoll(s, &pos);
        if (pos != s.size() || val <= 0 || val > kMaxSize) return false;
        out = static_cast<int>(val);
        return true;
    } catch (...) {
        return false;
    }
}

bool MemoryManager::parseStrategy(const string& name, Strategy& out) {
    const string key = toLower(name);
    if (key == "firstfit")      out = Strategy::FirstFit;
    else if (key == "bestfit")  out = Strategy::BestFit;
    else if (key == "worstfit") out = Strategy::WorstFit;
    else return false;
    return true;
}

string MemoryManager::strategyLabel(Strategy s) {
    switch (s) {
        case Strategy::FirstFit: return "First Fit";
        case Strategy::BestFit:  return "Best Fit";
        case Strategy::WorstFit: return "Worst Fit";
    }
    return "";
}

void MemoryManager::invalidateResult() {
    hasResult_ = false;
    lastResult_ = SimResult();
    lastStrategy_.clear();
}

// ---------------------------------------------------------------- command routing

bool MemoryManager::canHandle(const vector<string>& tokens) const {
    if (tokens.size() < 2) return false;
    const string a = toLower(tokens[0]);
    const string b = toLower(tokens[1]);
    if (a == "add" || a == "delete") return b == "block" || b == "request";
    if (a == "run") {
        Strategy s = Strategy::FirstFit;
        return parseStrategy(b, s);
    }
    if (a == "display" || a == "reset" || a == "compare") return b == "memory";
    return false;
}

string MemoryManager::handleCommand(const vector<string>& tokens) {
    if (tokens.empty()) return "";
    const string a = toLower(tokens[0]);
    const string b = tokens.size() > 1 ? toLower(tokens[1]) : string();

    if (a == "add" && (b == "block" || b == "request")) {
        if (tokens.size() != 3) return "[ERROR] Syntax: add " + b + " <size>";
        int size = 0;
        if (!parsePositiveInt(tokens[2], size)) {
            return string("[ERROR] ") + (b == "block" ? "Block" : "Request") +
                   " size must be an integer from 1 to " + to_string(kMaxSize) + ".";
        }
        return b == "block" ? addBlock(size) : addRequest(size);
    }

    if (a == "delete" && (b == "block" || b == "request")) {
        if (tokens.size() != 3) return "[ERROR] Syntax: delete " + b + " <id>";
        return b == "block" ? deleteBlock(tokens[2]) : deleteRequest(tokens[2]);
    }

    if (a == "run") {
        if (tokens.size() != 2) return "[ERROR] Syntax: run FirstFit|BestFit|WorstFit";
        return runStrategy(tokens[1]);
    }

    if (tokens.size() == 2 && b == "memory") {
        if (a == "display") return displayMemory();
        if (a == "compare") return compareStrategies();
        if (a == "reset")   return reset();
    }

    return "[ERROR] Unknown memory command. Use: add block <size>, add request <size>, "
           "delete block <id>, delete request <id>, run FirstFit|BestFit|WorstFit, "
           "compare memory, display memory, reset memory.";
}

// ---------------------------------------------------------------- data entry

string MemoryManager::addBlock(int size) {
    if (size <= 0 || size > kMaxSize) {
        return "[ERROR] Block size must be an integer from 1 to " + to_string(kMaxSize) + ".";
    }
    invalidateResult();   // old result no longer matches the data
    string id = "B" + to_string(nextBlockId_++);
    blocks_.push_back({id, size});
    return "[OK] Memory block " + id + " added (Size = " + to_string(size) + ")";
}

string MemoryManager::addRequest(int size) {
    if (size <= 0 || size > kMaxSize) {
        return "[ERROR] Request size must be an integer from 1 to " + to_string(kMaxSize) + ".";
    }
    invalidateResult();
    string id = "R" + to_string(nextRequestId_++);
    requests_.push_back({id, size});
    return "[OK] Memory request " + id + " added (Size = " + to_string(size) + ")";
}

string MemoryManager::deleteBlock(const string& id) {
    const string key = toUpper(id);
    auto it = find_if(blocks_.begin(), blocks_.end(),
                           [&](const MemoryBlock& b) { return b.id == key; });
    if (it == blocks_.end()) return "[ERROR] Block '" + id + "' not found.";
    blocks_.erase(it);
    invalidateResult();
    return "[OK] Memory block " + key + " deleted.";
}

string MemoryManager::deleteRequest(const string& id) {
    const string key = toUpper(id);
    auto it = find_if(requests_.begin(), requests_.end(),
                           [&](const MemoryRequest& r) { return r.id == key; });
    if (it == requests_.end()) return "[ERROR] Request '" + id + "' not found.";
    requests_.erase(it);
    invalidateResult();
    return "[OK] Memory request " + key + " deleted.";
}

// ---------------------------------------------------------------- simulation

MemoryManager::SimResult MemoryManager::simulate(Strategy s) const {
    SimResult r;
    r.finalFree.resize(blocks_.size());
    for (size_t i = 0; i < blocks_.size(); ++i) r.finalFree[i] = blocks_[i].size;
    r.perBlock.resize(blocks_.size());

    for (const auto& req : requests_) {
        int chosen = -1;
        for (size_t i = 0; i < blocks_.size(); ++i) {
            const int freeSpace = r.finalFree[i];
            if (freeSpace < req.size) continue;

            if (s == Strategy::FirstFit) {
                chosen = static_cast<int>(i);
                break;
            } else if (s == Strategy::BestFit) {
                if (chosen == -1 || freeSpace < r.finalFree[chosen]) chosen = static_cast<int>(i);
            } else {  // WorstFit
                if (chosen == -1 || freeSpace > r.finalFree[chosen]) chosen = static_cast<int>(i);
            }
        }

        AllocationEntry e;
        e.requestId = req.id;
        e.requestSize = req.size;

        if (chosen != -1) {
            e.blockId = blocks_[chosen].id;
            e.holeBefore = r.finalFree[chosen];
            r.finalFree[chosen] -= req.size;          // block is split: leftover stays usable
            e.remainingInBlock = r.finalFree[chosen];
            e.allocated = true;
            r.perBlock[chosen].push_back({req.id, req.size});
            r.totalAllocated += req.size;
        } else {
            e.blockId = "None";
            e.totalFreeAtFailure = accumulate(r.finalFree.begin(), r.finalFree.end(), 0LL);
            e.largestHoleAtFailure =
                r.finalFree.empty() ? 0 : *max_element(r.finalFree.begin(), r.finalFree.end());
            ++r.failedCount;
        }
        r.entries.push_back(e);
    }
    return r;
}

string MemoryManager::runStrategy(const string& strategyName) {
    Strategy s = Strategy::FirstFit;
    if (!parseStrategy(strategyName, s)) {
        return "[ERROR] Invalid strategy '" + strategyName +
               "'. Choose FirstFit, BestFit, or WorstFit.";
    }
    if (blocks_.empty())   return "[ERROR] No memory blocks defined. Use 'add block <size>'.";
    if (requests_.empty()) return "[ERROR] No memory requests defined. Use 'add request <size>'.";

    // Simulated on copies inside simulate(): you can run all strategies on the same data.
    lastResult_ = simulate(s);
    lastStrategy_ = strategyLabel(s);
    hasResult_ = true;
    return formatResult(lastResult_, lastStrategy_);
}

// ---------------------------------------------------------------- formatting

string MemoryManager::formatMap(const SimResult& r) const {
    int maxSize = 1;
    size_t labelW = 0;
    vector<string> labels;
    for (const auto& b : blocks_) {
        maxSize = max(maxSize, b.size);
        labels.push_back(b.id + " [" + to_string(b.size) + "]");
        labelW = max(labelW, labels.back().size());
    }
    const double scale = 40.0 / maxSize;   // biggest block ~40 characters wide

    auto seg = [&](const string& text, int size) {
        const int minW = static_cast<int>(text.size()) + 2;
        const int w = max(minW, static_cast<int>(lround(size * scale)));
        const int pad = w - static_cast<int>(text.size());
        const int padLeft = pad / 2;
        return "|" + string(static_cast<size_t>(padLeft), ' ') + text +
               string(static_cast<size_t>(pad - padLeft), ' ');
    };

    ostringstream oss;
    oss << "Memory Map (final state)\n";
    for (size_t i = 0; i < blocks_.size(); ++i) {
        oss << left << setw(static_cast<int>(labelW)) << labels[i] << " ";
        for (const auto& a : r.perBlock[i]) oss << seg(a.first, a.second);
        if (r.finalFree[i] > 0) oss << seg("free", r.finalFree[i]);
        oss << "|";
        if (r.finalFree[i] > 0) oss << "  (free: " << r.finalFree[i] << ")";
        oss << "\n";
    }
    return oss.str();
}

string MemoryManager::formatResult(const SimResult& r, const string& label) const {
    const vector<int> w = {7, 8, 5, 9, 8, 13};
    ostringstream oss;

    oss << "Memory Allocation Result - " << label << "\n";
    oss << tableBorder(w);
    oss << tableRow({"Request", "Req Size", "Block", "Hole Size", "Leftover", "Status"}, w);
    oss << tableBorder(w);
    for (const auto& e : r.entries) {
        oss << tableRow({e.requestId,
                         to_string(e.requestSize),
                         e.blockId,
                         e.allocated ? to_string(e.holeBefore) : string("-"),
                         e.allocated ? to_string(e.remainingInBlock) : string("-"),
                         e.allocated ? "Allocated" : "Not Allocated"},
                        w);
    }
    oss << tableBorder(w) << "\n";

    oss << formatMap(r) << "\n";

    long long capacity = 0;
    for (const auto& b : blocks_) capacity += b.size;
    const long long totalFree = accumulate(r.finalFree.begin(), r.finalFree.end(), 0LL);
    const int largest = r.finalFree.empty() ? 0 : *max_element(r.finalFree.begin(), r.finalFree.end());
    const double util = capacity > 0 ? 100.0 * static_cast<double>(r.totalAllocated) / capacity : 0.0;

    oss << "Total Allocated: " << r.totalAllocated
        << " | Total Free: " << totalFree
        << " | Largest Hole: " << largest
        << " | Utilization: " << percent(util)
        << " | Failed Requests: " << r.failedCount;

    for (const auto& e : r.entries) {
        if (e.allocated) continue;
        oss << "\n[NOTE] " << e.requestId << " (" << e.requestSize << ") not allocated: ";
        if (e.requestSize <= e.totalFreeAtFailure) {
            oss << "external fragmentation - " << e.totalFreeAtFailure
                << " units were free in total, but the largest hole was only "
                << e.largestHoleAtFailure << ".";
        } else {
            oss << "not enough free memory (" << e.totalFreeAtFailure << " units free).";
        }
    }
    return oss.str();
}

string MemoryManager::compareStrategies() const {
    if (blocks_.empty())   return "[ERROR] No memory blocks defined. Use 'add block <size>'.";
    if (requests_.empty()) return "[ERROR] No memory requests defined. Use 'add request <size>'.";

    long long capacity = 0;
    for (const auto& b : blocks_) capacity += b.size;

    const vector<int> w = {9, 9, 6, 10, 12, 11};
    ostringstream oss;
    oss << "Memory Strategy Comparison (same blocks, same requests)\n";
    oss << tableBorder(w);
    oss << tableRow({"Strategy", "Allocated", "Failed", "Total Free", "Largest Hole", "Utilization"}, w);
    oss << tableBorder(w);

    const Strategy all[] = {Strategy::FirstFit, Strategy::BestFit, Strategy::WorstFit};
    vector<int> failed;
    for (Strategy s : all) {
        const SimResult r = simulate(s);
        const long long totalFree = accumulate(r.finalFree.begin(), r.finalFree.end(), 0LL);
        const int largest = *max_element(r.finalFree.begin(), r.finalFree.end());
        const double util = capacity > 0 ? 100.0 * static_cast<double>(r.totalAllocated) / capacity : 0.0;
        failed.push_back(r.failedCount);
        oss << tableRow({strategyLabel(s), to_string(r.totalAllocated),
                         to_string(r.failedCount), to_string(totalFree),
                         to_string(largest), percent(util)},
                        w);
    }
    oss << tableBorder(w);

    const int minFailed = *min_element(failed.begin(), failed.end());
    vector<string> best;
    for (size_t i = 0; i < failed.size(); ++i) {
        if (failed[i] == minFailed) best.push_back(strategyLabel(all[i]));
    }
    if (best.size() == failed.size()) {
        oss << "All strategies satisfied the same number of requests.";
    } else {
        oss << "Most requests satisfied by: ";
        for (size_t i = 0; i < best.size(); ++i) oss << (i ? ", " : "") << best[i];
        oss << ".";
    }
    return oss.str();
}

string MemoryManager::displayMemory() const {
    ostringstream oss;

    oss << "Memory Blocks:\n";
    if (blocks_.empty()) {
        oss << "  (none)\n";
    } else {
        const vector<int> w = {5, 8};
        oss << tableBorder(w) << tableRow({"Block", "Size"}, w) << tableBorder(w);
        for (const auto& b : blocks_) oss << tableRow({b.id, to_string(b.size)}, w);
        oss << tableBorder(w);
    }

    oss << "\nMemory Requests:\n";
    if (requests_.empty()) {
        oss << "  (none)\n";
    } else {
        const vector<int> w = {7, 8};
        oss << tableBorder(w) << tableRow({"Request", "Size"}, w) << tableBorder(w);
        for (const auto& r : requests_) oss << tableRow({r.id, to_string(r.size)}, w);
        oss << tableBorder(w);
    }

    if (hasResult_) oss << "\n" << formatResult(lastResult_, lastStrategy_);
    return stripTrailingNewline(oss.str());
}

string MemoryManager::reset() {
    blocks_.clear();
    requests_.clear();
    invalidateResult();
    nextBlockId_ = 1;
    nextRequestId_ = 1;
    return "[OK] Memory blocks and requests cleared.";
}
