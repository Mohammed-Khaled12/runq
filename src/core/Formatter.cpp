#include "core/Formatter.h"
#include <algorithm>
#include <iomanip>
#include <sstream>
#include <string>

namespace Formatter {
    std::string processTable(const std::vector<Process> &processes) {
        if (processes.empty()) {
            return "No processes.";
        }

        std::size_t pidW = 3; // "PID"
        std::size_t atW = 2; // "AT"
        std::size_t btW = 2; // "BT"
        std::size_t priW = 3; // "PRI"

        for (const auto &p: processes) {
            pidW = std::max(pidW, p.pid().size());
            atW = std::max(atW, std::to_string(p.arrivalTime).size());
            btW = std::max(btW, std::to_string(p.burstTime).size());
            priW = std::max(priW, std::to_string(p.priority).size());
        }

        const std::string border = "+" + std::string(pidW + 2, '-')
                                   + "+" + std::string(atW + 2, '-')
                                   + "+" + std::string(btW + 2, '-')
                                   + "+" + std::string(priW + 2, '-') + "+\n";

        std::ostringstream oss;
        oss << std::left << border
                << "| " << std::setw(static_cast<int>(pidW)) << "PID"
                << " | " << std::setw(static_cast<int>(atW)) << "AT"
                << " | " << std::setw(static_cast<int>(btW)) << "BT"
                << " | " << std::setw(static_cast<int>(priW)) << "PRI" << " |\n"
                << border;

        for (const auto &p: processes) {
            oss << "| " << std::setw(static_cast<int>(pidW)) << p.pid()
                    << " | " << std::setw(static_cast<int>(atW)) << p.arrivalTime
                    << " | " << std::setw(static_cast<int>(btW)) << p.burstTime
                    << " | " << std::setw(static_cast<int>(priW)) << p.priority << " |\n";
        }

        oss << border;
        return oss.str();
    }

    std::string scheduleResult(const ScheduleResult &result) {
        std::ostringstream oss;
        oss << "=== " << result.algorithmName << " ===\n";

        // Gantt Chart (ASCII proportional)
        if (result.segments.empty()) {
            oss << "\nGantt: (empty)\n";
        } else {
            const int maxTotalChars = 80;
            const int maxSegChars = 24;
            int unitWidth = 4;
            while (unitWidth > 1 && result.makespan * unitWidth > maxTotalChars) {
                --unitWidth;
            }

            std::string border = "+";
            std::string mid = "|";
            std::string timeLine;
            std::size_t col = 0;

            auto putTime = [&](std::size_t targetCol, int value) {
                if (timeLine.size() < targetCol) {
                    timeLine.append(targetCol - timeLine.size(), ' ');
                } else if (!timeLine.empty()) {
                    timeLine.push_back(' ');
                }
                timeLine += std::to_string(value);
            };

            for (const auto &seg: result.segments) {
                const int dur = seg.end - seg.start;
                const int minInner = static_cast<int>(seg.label.size()) + 2;
                int inner = dur * unitWidth - 1;
                if (inner > maxSegChars) inner = maxSegChars;
                if (inner < minInner) inner = minInner;

                const int pad = inner - static_cast<int>(seg.label.size());
                const int leftPad = pad / 2;
                const int rightPad = pad - leftPad;

                border.append(static_cast<std::size_t>(inner), '-');
                border.push_back('+');

                mid.append(static_cast<std::size_t>(leftPad), ' ');
                mid += seg.label;
                mid.append(static_cast<std::size_t>(rightPad), ' ');
                mid.push_back('|');

                putTime(col, seg.start);
                col += static_cast<std::size_t>(inner) + 1;
            }
            putTime(col, result.segments.back().end);

            oss << '\n' << border << '\n'
                    << mid << '\n'
                    << border << '\n'
                    << timeLine << "\n\n";
        }

        // Results table (PID | AT | BT | CT | WT | TAT)
        oss << std::left
                << std::setw(8) << "PID"
                << std::setw(8) << "AT"
                << std::setw(8) << "BT"
                << std::setw(8) << "CT"
                << std::setw(8) << "WT"
                << "TAT\n";
        oss << std::string(44, '-') << '\n';

        for (const auto &m: result.metrics) {
            oss << std::left
                    << std::setw(8) << m.pid
                    << std::setw(8) << m.arrivalTime
                    << std::setw(8) << m.burstTime
                    << std::setw(8) << m.completionTime
                    << std::setw(8) << m.waitingTime
                    << m.turnaroundTime << '\n';
        }

        oss << std::fixed << std::setprecision(2)
                << "\nAvg WT           : " << result.avgWaitingTime
                << "\nAvg TAT          : " << result.avgTurnaroundTime
                << "\nMakespan         : " << result.makespan
                << "\nContext Switches : " << result.contextSwitches;

        return oss.str();
    }
}
