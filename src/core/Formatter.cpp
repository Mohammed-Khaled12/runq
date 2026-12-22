#include "core/Formatter.h"
#include <iomanip>
#include <sstream>

namespace Formatter {
    std::string processTable(const std::vector<Process> &processes) {
        if (processes.empty()) {
            return "No processes.";
        }

        std::ostringstream oss;
        oss << std::left
                << std::setw(8) << "PID"
                << std::setw(8) << "AT"
                << std::setw(8) << "BT"
                << "PRI\n";
        oss << std::string(28, '-') << '\n';

        for (const auto &p: processes) {
            oss << std::left
                    << std::setw(8) << p.pid()
                    << std::setw(8) << p.arrivalTime
                    << std::setw(8) << p.burstTime
                    << p.priority << '\n';
        }

        return oss.str();
    }

    std::string scheduleResult(const ScheduleResult &result) {
        std::ostringstream oss;
        oss << "=== " << result.algorithmName << " ===\n";

        oss << std::left
                << std::setw(8) << "PID"
                << std::setw(8) << "AT"
                << std::setw(8) << "BT"
                << std::setw(8) << "CT"
                << std::setw(8) << "TAT"
                << "WT\n";
        oss << std::string(44, '-') << '\n';

        for (const auto &m: result.metrics) {
            oss << std::left
                    << std::setw(8) << m.pid
                    << std::setw(8) << m.arrivalTime
                    << std::setw(8) << m.burstTime
                    << std::setw(8) << m.completionTime
                    << std::setw(8) << m.turnaroundTime
                    << m.waitingTime << '\n';
        }

        oss << "\nGantt: ";
        if (result.segments.empty()) {
            oss << "(empty)";
        } else {
            oss << '|';
            for (const auto &seg: result.segments) {
                oss << ' ' << seg.label << " (" << seg.start << '-' << seg.end << ") |";
            }
        }

        oss << std::fixed << std::setprecision(2)
                << "\n\nAvg WT           : " << result.avgWaitingTime
                << "\nAvg TAT          : " << result.avgTurnaroundTime
                << "\nMakespan         : " << result.makespan
                << "\nContext Switches : " << result.contextSwitches;

        return oss.str();
    }
}
