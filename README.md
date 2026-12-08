# Real-Time Traffic Management System (C++ Architecture & Initial Structure)

Initial system architecture, intersection/road/vehicle data models, workflow flowchart, and compilable C++17 project skeleton for the **Real-Time Traffic Management System** using a Greedy Scheduling Algorithm.

---

## Project Structure

```text
Traffic-Management-System/
│
├── include/                     # Component interfaces & data structures
│   ├── traffic_data.h           # VehicleType, Vehicle, Road, Intersection, TrafficDataManager
│   ├── greedy_algorithm.h       # SchedulerConfig, SignalPhasePlan, SchedulePlan, GreedyScheduler
│   ├── traffic_light.h          # SignalState, RoadSignalStatus, TrafficLightController
│   └── waiting_time.h           # WaitingStats, StrategyComparison, WaitingTimeAnalyzer
│
├── src/                         # Initial C++ skeleton stubs (ready for team implementation)
│   ├── main.cpp                 # Pipeline entry point wiring all 4 components
│   ├── traffic_data.cpp
│   ├── greedy_algorithm.cpp
│   ├── traffic_light.cpp
│   └── waiting_time.cpp
│
├── docs/
│   ├── flowchart.png            # Main workflow flowchart
│   └── project_report.md        # Architecture, intersection model & component contracts
│
├── tests/
│   └── test_cases.md            # Planned verification checklist for team modules
│
└── README.md
```

---

## Component Interaction Summary

1. **`TrafficDataManager`** builds and validates the `Intersection` model containing `Road` queues of `Vehicle` objects.
2. **`GreedyScheduler`** reads the `Intersection`, scores each `Road`, and outputs an ordered `SchedulePlan`.
3. **`WaitingTimeAnalyzer`** compares Fixed-Time round-robin vs. the greedy `SchedulePlan`.
4. **`TrafficLightController`** executes each phase (`GREEN -> YELLOW -> RED`) and updates vehicle queues on the `Intersection`.

---

## Build Check (Skeleton)

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/main.cpp src/traffic_data.cpp src/greedy_algorithm.cpp src/traffic_light.cpp src/waiting_time.cpp -o traffic_system
```

See [docs/project_report.md](docs/project_report.md) for the complete architecture design and [docs/flowchart.png](docs/flowchart.png) for the system workflow.
