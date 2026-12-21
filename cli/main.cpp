#include <iostream>
#include <string>
#include "Engine.h"

int main() {
    Engine engine;
    std::string line;
    std::cout << "runq ready. Type 'help' or 'exit'.\n";
    while (std::cout << "runq> " && std::getline(std::cin, line)) {
        auto res = engine.execute(line);
        if (!res.text.empty()) std::cout << res.text << '\n';
        if (res.shouldExit) break;
    }
}
