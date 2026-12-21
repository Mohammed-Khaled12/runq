#pragma once
#include <string>
#include <vector>

struct CommandResult {
    std::string text;
    bool isError = false;
    bool shouldExit = false;
};

struct Process {
    int id = 0;
    int arrivalTime = 0;
    int burstTime = 0;
    int priority = 0; // lower = higher priority

    std::string pid() const { return "P" + std::to_string(id); }
};

struct GanttSegment {
    std::string label; // "P1" or "IDLE"
    int start = 0;
    int end = 0;
};

struct ProcessMetrics {
    std::string pid;
    int arrivalTime = 0;
    int burstTime = 0;
    int completionTime = 0;
    int turnaroundTime = 0;
    int waitingTime = 0;
};

struct ScheduleResult {
    std::string algorithmName;
    std::vector<GanttSegment> segments;
    std::vector<ProcessMetrics> metrics;
    double avgWaitingTime = 0.0;
    double avgTurnaroundTime = 0.0;
    int makespan = 0;
    int contextSwitches = 0;
};
