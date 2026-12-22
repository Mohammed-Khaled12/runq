#include "bonus/Memory.h"
#include <algorithm>
#include <iomanip>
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
        if (s.empty()) return false;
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

    std::string makeBorder(const std::vector<std::size_t> &widths) {
        std::string b = "+";
        for (std::size_t w: widths) {
            b.append(w + 2, '-');
            b.push_back('+');
        }
        b.push_back('\n');
        return b;
    }

    enum class Strategy { FirstFit, BestFit, WorstFit };

    std::string strategyName(Strategy s) {
        switch (s) {
            case Strategy::FirstFit: return "First Fit";
            case Strategy::BestFit: return "Best Fit";
            case Strategy::WorstFit: return "Worst Fit";
        }
        return "";
    }
}

CommandResult Memory::handle(const std::vector<std::string> &tokens) {
    if (tokens.size() < 2) {
        return {"[ERROR] Invalid memory command", true, false};
    }

    const std::string op = lowerit(tokens[0]);
    const std::string target = lowerit(tokens[1]);

    if (op == "add" && target == "block") return hAddBlock(tokens);
    if (op == "add" && target == "request") return hAddRequest(tokens);
    if (op == "display" && target == "memory") return hDisplay(tokens);
    if (op == "reset" && target == "memory") return hReset(tokens);
    if (op == "run" && (target == "firstfit" || target == "bestfit" || target == "worstfit")) {
        return hRun(tokens);
    }

    return {"[ERROR] Unknown memory command", true, false};
}

CommandResult Memory::hAddBlock(const std::vector<std::string> &tokens) {
    if (tokens.size() != 3) {
        return {"[ERROR] Try: add block <size>", true, false};
    }

    int size = 0;
    if (!parseInt(tokens[2], size) || size <= 0) {
        return {"[ERROR] Block size must be a positive integer (> 0)", true, false};
    }

    const int id = nextBlockId_++;
    blocks_.push_back({id, size});
    hasLastResult_ = false;
    lastResultText_.clear();

    return {"Added block B" + std::to_string(id) + " (size=" + std::to_string(size) + ")", false, false};
}

CommandResult Memory::hAddRequest(const std::vector<std::string> &tokens) {
    if (tokens.size() != 3) {
        return {"[ERROR] Try: add request <size>", true, false};
    }

    int size = 0;
    if (!parseInt(tokens[2], size) || size <= 0) {
        return {"[ERROR] Request size must be a positive integer (> 0)", true, false};
    }

    const int id = nextRequestId_++;
    requests_.push_back({id, size});
    hasLastResult_ = false;
    lastResultText_.clear();

    return {"Added request R" + std::to_string(id) + " (size=" + std::to_string(size) + ")", false, false};
}

CommandResult Memory::hReset(const std::vector<std::string> &tokens) {
    if (tokens.size() != 2) {
        return {"[ERROR] Try: reset memory", true, false};
    }

    blocks_.clear();
    requests_.clear();
    nextBlockId_ = 1;
    nextRequestId_ = 1;
    hasLastResult_ = false;
    lastResultText_.clear();

    return {"Memory reset successfully.", false, false};
}

CommandResult Memory::hDisplay(const std::vector<std::string> &tokens) const {
    if (tokens.size() != 2) {
        return {"[ERROR] Try: display memory", true, false};
    }
    if (blocks_.empty() && requests_.empty()) {
        return {"No memory blocks or requests.", false, false};
    }
    if (hasLastResult_) {
        return {lastResultText_, false, false};
    }

    std::ostringstream oss;
    oss << "=== Memory State ===\n";

    oss << "\nBlocks:\n";
    if (blocks_.empty()) {
        oss << "(none)\n";
    } else {
        std::size_t idW = 5; // "Block"
        std::size_t sizeW = 4; // "Size"
        for (const auto &b: blocks_) {
            idW = std::max(idW, 1 + std::to_string(b.id).size());
            sizeW = std::max(sizeW, std::to_string(b.size).size());
        }
        const std::string border = makeBorder({idW, sizeW});
        oss << std::left << border
                << "| " << std::setw(static_cast<int>(idW)) << "Block"
                << " | " << std::setw(static_cast<int>(sizeW)) << "Size" << " |\n"
                << border;
        for (const auto &b: blocks_) {
            oss << "| " << std::setw(static_cast<int>(idW)) << ("B" + std::to_string(b.id))
                    << " | " << std::setw(static_cast<int>(sizeW)) << b.size << " |\n";
        }
        oss << border;
    }

    oss << "\nRequests:\n";
    if (requests_.empty()) {
        oss << "(none)\n";
    } else {
        std::size_t idW = 3; // "Req"
        std::size_t sizeW = 4; // "Size"
        for (const auto &r: requests_) {
            idW = std::max(idW, 1 + std::to_string(r.id).size());
            sizeW = std::max(sizeW, std::to_string(r.size).size());
        }
        const std::string border = makeBorder({idW, sizeW});
        oss << std::left << border
                << "| " << std::setw(static_cast<int>(idW)) << "Req"
                << " | " << std::setw(static_cast<int>(sizeW)) << "Size" << " |\n"
                << border;
        for (const auto &r: requests_) {
            oss << "| " << std::setw(static_cast<int>(idW)) << ("R" + std::to_string(r.id))
                    << " | " << std::setw(static_cast<int>(sizeW)) << r.size << " |\n";
        }
        oss << border;
    }

    if (!blocks_.empty() && !requests_.empty()) {
        oss << "\nTip: run firstfit | run bestfit | run worstfit";
    }

    return {oss.str(), false, false};
}

CommandResult Memory::hRun(const std::vector<std::string> &tokens) {
    if (tokens.size() != 2) {
        return {"[ERROR] Try: run <firstfit|bestfit|worstfit>", true, false};
    }
    if (blocks_.empty()) {
        return {"[ERROR] No memory blocks to allocate", true, false};
    }
    if (requests_.empty()) {
        return {"[ERROR] No memory requests to allocate", true, false};
    }

    const std::string target = lowerit(tokens[1]);
    Strategy strategy = Strategy::FirstFit;
    if (target == "firstfit") {
        strategy = Strategy::FirstFit;
    } else if (target == "bestfit") {
        strategy = Strategy::BestFit;
    } else if (target == "worstfit") {
        strategy = Strategy::WorstFit;
    } else {
        return {"[ERROR] Try: run <firstfit|bestfit|worstfit>", true, false};
    }

    const std::size_t numBlocks = blocks_.size();
    std::vector<int> remaining(numBlocks);
    for (std::size_t i = 0; i < numBlocks; ++i) {
        remaining[i] = blocks_[i].size;
    }

    struct AllocRow {
        std::string req;
        int size = 0;
        std::string block;
        std::string status;
    };

    std::vector<AllocRow> rows;
    rows.reserve(requests_.size());
    std::size_t allocatedCount = 0;

    for (const auto &r: requests_) {
        std::size_t chosen = numBlocks; // sentinel: not found
        for (std::size_t i = 0; i < numBlocks; ++i) {
            if (remaining[i] < r.size) continue;
            if (chosen == numBlocks) {
                chosen = i;
                if (strategy == Strategy::FirstFit) break;
            } else if (strategy == Strategy::BestFit && remaining[i] < remaining[chosen]) {
                chosen = i;
            } else if (strategy == Strategy::WorstFit && remaining[i] > remaining[chosen]) {
                chosen = i;
            }
        }

        if (chosen == numBlocks) {
            rows.push_back({"R" + std::to_string(r.id), r.size, "-", "NOT ALLOCATED"});
        } else {
            remaining[chosen] -= r.size;
            ++allocatedCount;
            rows.push_back({
                "R" + std::to_string(r.id),
                r.size,
                "B" + std::to_string(blocks_[chosen].id),
                std::to_string(remaining[chosen])
            });
        }
    }

    std::ostringstream oss;
    oss << "=== Memory Allocation: " << strategyName(strategy) << " ===\n";

    // Allocation table
    std::size_t rW = 3, rsW = 4, rbW = 5, remW = 9; // "Req", "Size", "Block", "Remaining"
    for (const auto &row: rows) {
        rW = std::max(rW, row.req.size());
        rsW = std::max(rsW, std::to_string(row.size).size());
        rbW = std::max(rbW, row.block.size());
        remW = std::max(remW, row.status.size());
    }
    const std::string aBorder = makeBorder({rW, rsW, rbW, remW});
    oss << "\nAllocation Table:\n" << std::left << aBorder
            << "| " << std::setw(static_cast<int>(rW)) << "Req"
            << " | " << std::setw(static_cast<int>(rsW)) << "Size"
            << " | " << std::setw(static_cast<int>(rbW)) << "Block"
            << " | " << std::setw(static_cast<int>(remW)) << "Remaining" << " |\n"
            << aBorder;
    for (const auto &row: rows) {
        oss << "| " << std::setw(static_cast<int>(rW)) << row.req
                << " | " << std::setw(static_cast<int>(rsW)) << row.size
                << " | " << std::setw(static_cast<int>(rbW)) << row.block
                << " | " << std::setw(static_cast<int>(remW)) << row.status << " |\n";
    }
    oss << aBorder;

    // Blocks table
    long long totalSize = 0;
    long long totalFree = 0;
    std::size_t bW = 5, bsW = 4, uW = 4, fW = 4; // "Block", "Size", "Used", "Free"
    for (std::size_t i = 0; i < numBlocks; ++i) {
        const int used = blocks_[i].size - remaining[i];
        totalSize += blocks_[i].size;
        totalFree += remaining[i];
        bW = std::max(bW, 1 + std::to_string(blocks_[i].id).size());
        bsW = std::max(bsW, std::to_string(blocks_[i].size).size());
        uW = std::max(uW, std::to_string(used).size());
        fW = std::max(fW, std::to_string(remaining[i]).size());
    }
    const std::string bBorder = makeBorder({bW, bsW, uW, fW});
    oss << "\nMemory Blocks:\n" << bBorder
            << "| " << std::setw(static_cast<int>(bW)) << "Block"
            << " | " << std::setw(static_cast<int>(bsW)) << "Size"
            << " | " << std::setw(static_cast<int>(uW)) << "Used"
            << " | " << std::setw(static_cast<int>(fW)) << "Free" << " |\n"
            << bBorder;
    for (std::size_t i = 0; i < numBlocks; ++i) {
        const int used = blocks_[i].size - remaining[i];
        oss << "| " << std::setw(static_cast<int>(bW)) << ("B" + std::to_string(blocks_[i].id))
                << " | " << std::setw(static_cast<int>(bsW)) << blocks_[i].size
                << " | " << std::setw(static_cast<int>(uW)) << used
                << " | " << std::setw(static_cast<int>(fW)) << remaining[i] << " |\n";
    }
    oss << bBorder;

    oss << "\nAllocated Requests : " << allocatedCount << " / " << requests_.size()
            << "\nTotal Memory       : " << totalSize
            << "\nTotal Used         : " << (totalSize - totalFree)
            << "\nTotal Free         : " << totalFree;

    lastResultText_ = oss.str();
    hasLastResult_ = true;
    return {lastResultText_, false, false};
}
