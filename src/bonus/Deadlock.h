// DeadlockManager.h - Banker's algorithm (safety + resource request) and deadlock detection.

#pragma once

#include <string>
#include <vector>

struct DeadlockProcess {
    std::string id;              // P0, P1, ...
    std::vector<int> allocation;
    std::vector<int> maxNeed;
    std::vector<int> need;       // maxNeed - allocation
    std::vector<int> request;    // Used by deadlock detection
    bool requestSet = false;     // true once 'set request' was used for this process
};

class DeadlockManager {
public:
    // ---- Pure logic results (no printing) -- handy for tests ----
    struct SafetyStep {
        std::string pid;
        std::vector<int> need;
        std::vector<int> workBefore;
        std::vector<int> workAfter;
    };
    struct SafetyResult {
        bool safe = false;
        std::vector<SafetyStep> steps;     // order in which processes can finish
        std::vector<std::string> stuck;    // processes that can never finish (unsafe case)
        std::vector<int> finalWork;
    };

    // True if the tokens are a deadlock command. Case-insensitive.
    bool canHandle(const std::vector<std::string>& tokens) const;

    // Routes tokenized commands. Returns terminal output (no trailing newline).
    std::string handleCommand(const std::vector<std::string>& tokens);

    std::string setResources(const std::vector<int>& available);
    std::string addProcess(const std::vector<int>& allocation,
                           const std::vector<int>& maxNeed);
    std::string deleteProcess(const std::string& pid);
    std::string modifyProcess(const std::string& pid,
                              const std::vector<int>& allocation,
                              const std::vector<int>& maxNeed);
    std::string setRequest(const std::string& pid,
                           const std::vector<int>& request);   // for detection
    std::string requestResources(const std::string& pid,
                                 const std::vector<int>& request); // Banker's resource-request
    std::string displayState() const;
    std::string checkSafeState() const;   // Banker's safety algorithm (with trace)
    std::string detectDeadlock() const;   // Deadlock detection
    std::string reset();

    SafetyResult runSafetyAlgorithm() const;
    bool isSafe() const { return runSafetyAlgorithm().safe; }

private:
    static constexpr int kMaxValue = 1000000;
    static constexpr size_t kMaxProcesses = 100;
    static constexpr size_t kMaxResourceTypes = 10;

    std::vector<int> available_;
    std::vector<DeadlockProcess> processes_;
    int nextPid_ = 0;

    static bool parseNonNegativeInt(const std::string& s, int& out);
    static bool parseIntList(const std::vector<std::string>& tokens, std::vector<int>& out);
    static bool parseAllocMax(const std::vector<std::string>& tokens, size_t start,
                              std::vector<int>& alloc, std::vector<int>& maxN, std::string& err);
    static std::vector<std::string> tail(const std::vector<std::string>& t, size_t from);
    static bool isLessOrEqual(const std::vector<int>& a, const std::vector<int>& b);
    static std::string vecToString(const std::vector<int>& v);
    static std::string joinNames(const std::vector<std::string>& names, const std::string& sep);
    static std::string renderTable(const std::vector<std::string>& headers,
                                   const std::vector<std::vector<std::string>>& rows);
    static std::string toLower(std::string s);
    static std::string toUpper(std::string s);
    static std::string stripTrailingNewline(std::string s);

    bool buildNeed(const std::vector<int>& alloc, const std::vector<int>& maxN,
                   std::vector<int>& need, std::string& err) const;
    int findProcessIndex(const std::string& pid) const;
};

