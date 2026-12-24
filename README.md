# runq

**An Interactive Operating Systems Scheduling Simulator**

`runq` is a CPU scheduling simulator built with **C++17**. It provides a command-line interface and an optional graphical interface powered by Qt6, allowing users to explore CPU scheduling algorithms, visualize execution timelines, and compare scheduling performance.

The project also includes a memory allocation simulator implementing three classic allocation strategies.

## Features

### CPU Scheduling

Supports six scheduling policies:

| Algorithm | Type | Description |
|---|---|---|
| FCFS | Non-preemptive | Executes processes in arrival order. |
| SJF | Non-preemptive | Selects the available process with the shortest burst time. |
| SRTF | Preemptive | Selects the process with the shortest remaining time. |
| Priority | Non-preemptive | Executes the available process with the highest priority. |
| Priority | Preemptive | Allows higher-priority processes to preempt the current process. |
| Round Robin | Preemptive | Assigns each process a configurable time quantum. |

**Priority convention:** A lower priority number represents a higher priority. For example, priority `1` is higher than priority `3`.

### Scheduling Analysis

Every scheduling execution provides:

- Gantt Chart visualization.
- Process completion times.
- Waiting time (WT).
- Turnaround time (TAT).
- Average waiting time.
- Average turnaround time.
- Makespan.
- Context switch count.

The simulator also supports comparing multiple scheduling algorithms using the same process set.

### Memory Allocation (Bonus)

The project includes three classic memory allocation strategies:

- **First Fit:** Selects the first suitable memory block.
- **Best Fit:** Selects the smallest suitable available block.
- **Worst Fit:** Selects the largest suitable available block.

Allocation results are displayed in a structured table.

### Graphical Interface

The optional Qt6 interface provides:

- Dark-themed desktop UI.
- Integrated command terminal.
- Process management controls.
- Algorithm selection and configurable Round Robin quantum.
- Color-coded Gantt Chart.
- Performance summary cards.
- Process metrics table.
- Algorithm comparison table.
- Demo process set for quick testing.

## Tech Stack

| Technology | Purpose |
|---|---|
| C++17 | Core implementation |
| CMake | Build configuration |
| Qt6 Widgets | Optional graphical interface |
| STL | Data structures and algorithms |

## Project Structure

```text
runq/
├── cli/
│   └── main.cpp
│
├── gui/
│   └── main.cpp
│
├── src/
│   ├── Engine.cpp
│   ├── Engine.h
│   ├── Types.h
│   │
│   ├── core/
│   │   ├── Scheduler.cpp
│   │   ├── Scheduler.h
│   │   ├── Formatter.cpp
│   │   └── Formatter.h
│   │
│   └── bonus/
│       ├── Memory.cpp
│       └── Memory.h
│
├── docs/
├── CMakeLists.txt
└── .gitignore
```

## Getting Started

### Prerequisites

- C++17 compatible compiler.
- CMake 3.16 or newer.
- Qt6 Widgets (only required for the GUI build).

### 1. Clone the Repository

```bash
git clone https://github.com/Mohammed-Khaled12/runq.git
cd runq
```

### 2. Build the CLI Version

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Run the generated executable:

**Linux / macOS**

```bash
./build/runq_cli
```

**Windows (Visual Studio generator)**

```powershell
.\build\Release\runq_cli.exe
```

The executable location may vary depending on your CMake generator.

### 3. Build the GUI Version

Make sure Qt6 Widgets is installed and discoverable by CMake.

```bash
cmake -S . -B build-gui -DBUILD_GUI=ON
cmake --build build-gui --config Release
```

Run the generated `runq_gui` executable from the build directory (or its `Release` subdirectory when using a multi-configuration generator).

**Note:** The GUI is disabled by default. Set `BUILD_GUI=ON` to enable it.

## Command Reference

The same command interface is available in the CLI and the integrated GUI terminal.

### Process Management

| Command | Description |
|---|---|
| `add process <at> <bt> [pri]` | Add a new process. |
| `delete process <pid>` | Delete a process. |
| `modify process <pid> <at> <bt> [pri]` | Modify process parameters. |
| `display processes` | Display all processes. |
| `reset processes` | Clear the process list. |

Where:

- `at`: Arrival Time.
- `bt`: Burst Time.
- `pri`: Priority (optional, defaults to `0`).

### Run Scheduling Algorithms

```text
run fcfs
run sjf
run srtf
run priority
run priority-p
run rr <quantum>
```

### Compare Algorithms

```text
compare
compare <quantum>
```

The comparison includes FCFS, SJF, SRTF, non-preemptive Priority, and preemptive Priority.

Providing a quantum also includes Round Robin.

### Memory Allocation

```text
add block <size>
add request <size>

display memory

run firstfit
run bestfit
run worstfit

reset memory
```

### General Commands

```text
help
clear
exit
quit
```

## Scheduling Metrics

The simulator uses the following standard formulas:

**Turnaround Time**

```text
TAT = Completion Time - Arrival Time
```

**Waiting Time**

```text
WT = Turnaround Time - Burst Time
```

**Average Waiting Time**

```text
Average WT = Sum of Waiting Times / Number of Processes
```

**Average Turnaround Time**

```text
Average TAT = Sum of Turnaround Times / Number of Processes
```

## Example Session

```text
add process 0 5 2
add process 2 3 1
add process 1 5 3

display processes

run fcfs

compare 2
```

This creates three processes, displays their information, runs FCFS, and compares the supported scheduling algorithms using a Round Robin quantum of 2.

## Project Goals

`runq` was developed as an educational project to explore fundamental Operating Systems concepts through practical implementation.

Its main goals are to:

- Understand CPU scheduling algorithms.
- Explore preemptive and non-preemptive scheduling.
- Analyze scheduling performance using quantitative metrics.
- Understand basic memory allocation strategies.
- Apply C++ programming concepts and modular project organization.
- Practice building command-line and desktop applications using CMake and Qt6.

---

**Built with C++17.**
