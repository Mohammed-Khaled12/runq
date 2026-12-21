// main.cpp - a small "CPU-SIM>" terminal that routes commands to both bonus parts.
// (When the bonus is merged into the team project, the team's own main/CommandParser
//  replaces this file and calls canHandle()/handleCommand() the same way.)
#include <cctype>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "DeadlockManager.h"
#include "MemoryManager.h"

using namespace std;

static vector<string> tokenize(const string& line) {
    istringstream iss(line);
    vector<string> tokens;
    string tok;
    while (iss >> tok) tokens.push_back(tok);
    return tokens;
}

static void printHelp() {
    cout << R"HELP(Memory Allocation:
  add block <size>                  Add a memory block (B1, B2, ...)
  add request <size>                Add a memory request (R1, R2, ...)
  delete block <id> | delete request <id>
  run FirstFit | BestFit | WorstFit Allocate requests with a strategy
  compare memory                    Compare all 3 strategies on the same data
  display memory                    Show blocks, requests and the last result
  reset memory                      Clear everything

Deadlock:
  set resources <r1> <r2> ...       Set the AVAILABLE instances per resource type
  add dl_process <alloc...> | <max...>      (spaces around the '|')
  modify dl_process <pid> <alloc...> | <max...>
  delete dl_process <pid>
  display deadlock                  Show Allocation / Max / Need / Request
  check safe state                  Banker's safety algorithm (with step trace)
  request <pid> <r1> <r2> ...       Banker's resource-request (grant or deny)
  set request <pid> <r1> <r2> ...   Set a waiting request (for detection)
  detect deadlock                   Deadlock detection
  reset deadlock                    Clear everything

help | exit)HELP" << "\n";
}

int main() {
    MemoryManager memoryManager;
    DeadlockManager deadlockManager;

    cout << "Bonus Simulator - Memory Allocation + Deadlock\n"
              << "Type 'help' for commands, 'exit' to quit.\n\n";

    string line;
    while (true) {
        cout << "CPU-SIM> " << flush;
        if (!getline(cin, line)) break;

        const vector<string> tokens = tokenize(line);
        if (tokens.empty()) continue;

        string first = tokens[0];
        for (char& c : first) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
        if (first == "exit" || first == "quit") break;
        if (first == "help") { printHelp(); continue; }

        string out;
        if (memoryManager.canHandle(tokens))        out = memoryManager.handleCommand(tokens);
        else if (deadlockManager.canHandle(tokens)) out = deadlockManager.handleCommand(tokens);
        else out = "[ERROR] Unknown command. Type 'help' to see the commands.";

        cout << out << "\n\n";
    }
    return 0;
}

