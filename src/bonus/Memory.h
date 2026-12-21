// MemoryManager.h - Memory allocation (First / Best / Worst Fit) for the CPU-SIM terminal.

#pragma once

#include <string>
#include <utility>
#include <vector>

struct MemoryBlock {
    std::string id;   // B1, B2, ...
    int size = 0;
};

struct MemoryRequest {
    std::string id;   // R1, R2, ...
    int size = 0;
};

struct AllocationEntry {
    std::string requestId;
    int requestSize = 0;
    std::string blockId;              // "None" if unallocated
    int holeBefore = 0;               // free space in that block just BEFORE this allocation
    int remainingInBlock = 0;         // free space left in that block AFTER this allocation
    bool allocated = false;
    // Only filled for failed requests (state of memory at the moment it failed):
    long long totalFreeAtFailure = 0;
    int largestHoleAtFailure = 0;
};

class MemoryManager {
public:
    // True if the tokens are a memory-allocation command (add/delete block|request,
    // run FirstFit|BestFit|WorstFit, display/reset/compare memory). Case-insensitive.
    bool canHandle(const std::vector<std::string>& tokens) const;

    // Routes tokenized commands like {"add", "block", "100"}.
    // Returns the terminal output (no trailing newline).
    std::string handleCommand(const std::vector<std::string>& tokens);

    // Core operations
    std::string addBlock(int size);
    std::string addRequest(int size);
    std::string deleteBlock(const std::string& id);
    std::string deleteRequest(const std::string& id);
    std::string runStrategy(const std::string& strategyName);
    std::string compareStrategies() const;   // runs all 3 strategies on the same data
    std::string displayMemory() const;
    std::string reset();

private:
    enum class Strategy { FirstFit, BestFit, WorstFit };

    struct SimResult {
        std::vector<AllocationEntry> entries;
        std::vector<int> finalFree;   // free space left in each block
        std::vector<std::vector<std::pair<std::string, int>>> perBlock; // (requestId, size)
        long long totalAllocated = 0;
        int failedCount = 0;
    };

    static constexpr int kMaxSize = 1000000;

    std::vector<MemoryBlock> blocks_;
    std::vector<MemoryRequest> requests_;
    bool hasResult_ = false;      // true only while lastResult_ matches blocks_/requests_
    SimResult lastResult_;
    std::string lastStrategy_;
    int nextBlockId_ = 1;
    int nextRequestId_ = 1;

    static bool parsePositiveInt(const std::string& s, int& out);
    static bool parseStrategy(const std::string& name, Strategy& out);
    static std::string strategyLabel(Strategy s);
    static std::string toLower(std::string s);
    static std::string toUpper(std::string s);
    static std::string stripTrailingNewline(std::string s);

    SimResult simulate(Strategy s) const;   // pure: never modifies blocks_/requests_
    void invalidateResult();
    std::string formatResult(const SimResult& r, const std::string& label) const;
    std::string formatMap(const SimResult& r) const;
};
