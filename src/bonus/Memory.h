#pragma once
#include <string>
#include <vector>
#include "Types.h"

class Memory {
public:
    CommandResult handle(const std::vector<std::string> &tokens);

private:
    struct Block {
        int id = 0;
        int size = 0;
    };

    struct Request {
        int id = 0;
        int size = 0;
    };

    std::vector<Block> blocks_;
    std::vector<Request> requests_;
    int nextBlockId_ = 1;
    int nextRequestId_ = 1;
    bool hasLastResult_ = false;
    std::string lastResultText_;

    CommandResult hAddBlock(const std::vector<std::string> &tokens);

    CommandResult hAddRequest(const std::vector<std::string> &tokens);

    CommandResult hDisplay(const std::vector<std::string> &tokens) const;

    CommandResult hReset(const std::vector<std::string> &tokens);

    CommandResult hRun(const std::vector<std::string> &tokens);
};
