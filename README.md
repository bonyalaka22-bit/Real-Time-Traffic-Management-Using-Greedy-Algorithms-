# Real-Time Traffic Management System (C++17)

The project models an intersection and generates an ordered signal schedule using a greedy traffic-priority algorithm. The scheduler analyzes queued vehicles, arrival rates, road discharge capacity, and emergency vehicles, then selects roads using an STL priority queue.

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
├── src/
│   ├── main.cpp                 # Pipeline entry point wiring all 4 components
│   ├── traffic_data.cpp
│   ├── greedy_algorithm.cpp     # Priority scoring and priority-queue scheduler
│   ├── traffic_light.cpp
│   └── waiting_time.cpp
│
├── docs/
│   ├── flowchart.png            # Main workflow flowchart
│   └── project_report.md        # Architecture, intersection model & component contracts
│
├── tests/
│   ├── test_cases.md
│   ├── test_greedy_scheduler.cpp
│   ├── test_traffic_light.cpp
│   └── test_traffic_data.cpp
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

## Build and Tests

```bash
# Full application
g++ -std=c++17 -Wall -Wextra -Werror -Iinclude src/main.cpp src/traffic_data.cpp src/greedy_algorithm.cpp src/traffic_light.cpp src/waiting_time.cpp -o traffic_system

# Greedy scheduler tests
g++ -std=c++17 -Wall -Wextra -Werror -Iinclude tests/test_greedy_scheduler.cpp src/greedy_algorithm.cpp src/traffic_data.cpp -o test_greedy_scheduler
./test_greedy_scheduler

# Traffic data tests
g++ -std=c++17 -Wall -Wextra -Werror -Iinclude tests/test_traffic_data.cpp src/traffic_data.cpp -o test_traffic_data
./test_traffic_data
```

See [docs/project_report.md](docs/project_report.md) for the priority formula, tie-breaking rules, complexity, and sample schedule. The waiting-time analyzer remains a separate unfinished component.

The application demonstrates signal changes by printing the status of every road as each scheduled phase moves through GREEN, YELLOW, and RED. Green time comes from each phase in the greedy schedule; yellow clearance is supplied to `TrafficLightController::executeCycle`.

```bash
g++ -std=c++17 -Wall -Wextra -Werror -Iinclude tests/test_traffic_light.cpp src/traffic_light.cpp src/traffic_data.cpp -o test_traffic_light
./test_traffic_light
```
