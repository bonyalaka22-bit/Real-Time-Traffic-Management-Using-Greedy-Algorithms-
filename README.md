# Real-Time Traffic Management System (C++17)

## Introduction & Problem Statement

Fixed-time (round-robin) traffic signals allocate identical green durations to every intersection approach in a static order, regardless of actual vehicle demand, arrival rates, or emergency vehicles. Under asymmetric traffic, empty or lightly loaded roads waste cycle time while congested lanes and emergency vehicles experience avoidable delays.

This project models a centralized signalized intersection in **C++17** and generates an ordered signal schedule using a **greedy priority-queue algorithm**. It prioritizes high-demand and emergency-carrying roads, allocates right-sized green phases within a configurable cycle budget, executes mutually exclusive `GREEN -> YELLOW -> RED` transitions while dequeuing vehicles, and evaluates waiting-time improvements against a fixed-time baseline.

---

## Project Structure

```text
Real-Time-Traffic-Management-Using-Greedy-Algorithms-/
│
├── include/                            # Component interfaces & data structures
│   ├── traffic_data.h                  # VehicleType, Vehicle, Road, Intersection, TrafficDataManager
│   ├── greedy_algorithm.h              # SchedulerConfig, SignalPhasePlan, SchedulePlan, GreedyScheduler
│   ├── traffic_light.h                 # SignalState, RoadSignalStatus, TrafficLightController
│   └── waiting_time.h                  # WaitingStats, StrategyComparison, WaitingTimeAnalyzer
│
├── src/
│   ├── main.cpp                        # End-to-end CLI pipeline wiring all 4 components
│   ├── traffic_data.cpp                # Default model, interactive input, validation, state summary
│   ├── greedy_algorithm.cpp            # Priority scoring, tie-breaking, and priority-queue scheduler
│   ├── traffic_light.cpp               # Signal cycle execution (GREEN -> YELLOW -> RED) & dequeuing
│   └── waiting_time.cpp                # Fixed-Time vs. Greedy waiting-time comparison & report
│
├── docs/
│   ├── flowchart.png                   # Main workflow flowchart
│   ├── project_report.md               # Final project report (architecture, algorithm, effectiveness)
│   ├── algorithm_complexity_analysis.md # Detailed time/space complexity & data structure analysis
│   └── sample_traffic_io.md            # Sample interactive inputs & outputs for TrafficDataManager
│
├── tests/
│   ├── sample_input.txt                # Sample 4-way intersection input for CLI piping
│   ├── test_cases.md                   # Unit test coverage summary
│   ├── test_traffic_data.cpp           # TrafficDataManager unit tests
│   ├── test_greedy_scheduler.cpp       # GreedyScheduler unit tests
│   └── test_traffic_light.cpp          # TrafficLightController unit tests
│
└── README.md
```

---

## Component Interaction Summary

1. **`TrafficDataManager`** builds, loads (interactive CLI or default 4-way sample), validates, and prints the `Intersection` model containing `Road` queues of `Vehicle` objects.
2. **`GreedyScheduler`** reads the `Intersection`, scores each non-empty `Road`, orders them via `std::priority_queue`, and outputs a `SchedulePlan` bounded by `[minGreenSeconds, maxGreenSeconds]` and `totalCycleSeconds`.
3. **`WaitingTimeAnalyzer`** evaluates the unmutated `Intersection` and `SchedulePlan` to compare **Fixed-Time (Round-Robin)** vs. **Greedy** waiting statistics (`totalWaitSeconds`, `averageWaitSeconds`, `maxWaitSeconds`, `improvementPercent`).
4. **`TrafficLightController`** validates the `SchedulePlan`, executes each phase sequentially (`GREEN -> YELLOW -> RED`) with mutual exclusion, and dequeues discharged vehicles from `Road::vehicles`.

---

## Algorithm & Complexity Overview

- **Priority Formula** (`GreedyScheduler::computeRoadPriority`):
  $$\text{priority} = \frac{\text{queuedCount} + \text{arrivalRatePerMin}}{\text{saturationFlowPerSec}} + \text{emergencyWeight} \times \text{emergencyCount}$$
- **Tie-Breaking**: Longest individual vehicle wait $\rightarrow$ ascending `roadId` $\rightarrow$ lexicographical `name` $\rightarrow$ original input order.
- **Complexity**:
  - `GreedyScheduler::buildSchedule`: $O(V + R \log R)$ time and $O(R)$ auxiliary space (for $R$ roads and $V$ queued vehicles).
  - Full pipeline (`main.cpp`): $O(R^2 + R \cdot L + V)$ time due to linear `roadId` lookups in `WaitingTimeAnalyzer` and `TrafficLightController` ($O(R)$ auxiliary space beyond input).

See [docs/project_report.md](docs/project_report.md) for the complete technical report and [docs/algorithm_complexity_analysis.md](docs/algorithm_complexity_analysis.md) for full derivations and data-structure trade-offs.

---

## Build, Run, and Test Commands

```bash
# Full application
g++ -std=c++17 -Wall -Wextra -Werror -Iinclude src/main.cpp src/traffic_data.cpp src/greedy_algorithm.cpp src/traffic_light.cpp src/waiting_time.cpp -o traffic_system

# Run full application interactively or with sample input
./traffic_system
./traffic_system < tests/sample_input.txt

# Traffic data unit tests
g++ -std=c++17 -Wall -Wextra -Werror -Iinclude tests/test_traffic_data.cpp src/traffic_data.cpp -o test_traffic_data
./test_traffic_data

# Greedy scheduler unit tests
g++ -std=c++17 -Wall -Wextra -Werror -Iinclude tests/test_greedy_scheduler.cpp src/greedy_algorithm.cpp src/traffic_data.cpp -o test_greedy_scheduler
./test_greedy_scheduler

# Traffic light controller unit tests
g++ -std=c++17 -Wall -Wextra -Werror -Iinclude tests/test_traffic_light.cpp src/traffic_light.cpp src/traffic_data.cpp -o test_traffic_light
./test_traffic_light
```

---

## Documentation & Sample Outputs

- **Final Project Report**: [docs/project_report.md](docs/project_report.md)
- **Algorithm Complexity Analysis**: [docs/algorithm_complexity_analysis.md](docs/algorithm_complexity_analysis.md)
- **Sample Input/Output Logs**: [docs/sample_traffic_io.md](docs/sample_traffic_io.md)
- **System Flowchart**: [docs/flowchart.png](docs/flowchart.png)
- **Test Cases Overview**: [tests/test_cases.md](tests/test_cases.md)
