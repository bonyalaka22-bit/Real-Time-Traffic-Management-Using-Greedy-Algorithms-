# System Architecture & Design: Real-Time Traffic Management System (C++)

## 1. Overview
This document defines the overall system architecture, traffic intersection model, road and vehicle data structures, workflow flowchart, and component interaction contracts for the **Real-Time Traffic Management System** in C++. It serves as the blueprint for team members implementing each module independently.

---

## 2. Main System Components

The system is decomposed into five cohesive modules separating data modeling, scheduling logic, signal execution, performance analysis, and CLI orchestration:

| Component | Header | Source Stub | Core Responsibility |
| :--- | :--- | :--- | :--- |
| **Traffic Data Manager** (`TrafficDataManager`) | `include/traffic_data.h` | `src/traffic_data.cpp` | Builds, loads, and validates `Intersection`, `Road`, and `Vehicle` models |
| **Greedy Scheduler** (`GreedyScheduler`) | `include/greedy_algorithm.h` | `src/greedy_algorithm.cpp` | Scores roads, handles emergency priority, and generates an ordered `SchedulePlan` |
| **Traffic Light Controller** (`TrafficLightController`) | `include/traffic_light.h` | `src/traffic_light.cpp` | Executes `GREEN -> YELLOW -> RED` transitions and dequeues discharged vehicles |
| **Waiting Time Analyzer** (`WaitingTimeAnalyzer`) | `include/waiting_time.h` | `src/waiting_time.cpp` | Computes Fixed-Time vs. Greedy waiting statistics (`StrategyComparison`) |
| **Application Driver** (`main`) | — | `src/main.cpp` | Wires the end-to-end control loop across all components |

---

## 3. Traffic Intersection Model

The intersection is modeled as a centralized signalized junction (`Intersection`) serving $N$ incoming road approaches (default: 4-way North/South/East/West intersection):

```text
                 [ Northbound Road ]
                  (vehicles queue)
                         |
                         v
[ Westbound Road ] ---> (X) <--- [ Eastbound Road ]
                         ^
                         |
                 [ Southbound Road ]
```

### Model Rules
1. **Mutual Exclusion**: At most one `Road` (`activeRoadId`) holds `SignalState::GREEN` or `SignalState::YELLOW` at any instant; all other roads hold `SignalState::RED`.
2. **Cycle Budget**: Each scheduling cycle distributes `SchedulerConfig::totalCycleSeconds` across active roads, bounded per road by `[minGreenSeconds, maxGreenSeconds]`, followed by `yellowSeconds` clearance between phases.
3. **Queue Discharge**: During a road's `GREEN` phase, vehicles depart from the front of `Road::vehicles` at `saturationFlowPerSec` vehicles/second.

---

## 4. Road and Vehicle Data Structures

Defined in `include/traffic_data.h`:

### 4.1 `VehicleType` & `Vehicle`
```cpp
enum class VehicleType { CAR, MOTORCYCLE, BUS, TRUCK, EMERGENCY };

struct Vehicle {
    int id;               // Unique vehicle identifier
    VehicleType type;     // Vehicle class (EMERGENCY triggers preemption)
    int arrivalTimeSec;   // Entry timestamp into road queue
    int waitTimeSec;      // Accumulated delay in seconds
    bool isEmergency() const;
};
```

### 4.2 `Road`
```cpp
struct Road {
    int roadId;                    // Unique road identifier
    std::string name;              // Human-readable approach name
    int laneCount;                 // Number of physical lanes on this approach
    double arrivalRatePerMin;      // Incoming arrival rate (veh/min)
    double saturationFlowPerSec;   // Discharge capacity during GREEN (veh/s)
    std::vector<Vehicle> vehicles; // FIFO queue of waiting vehicles

    int queuedCount() const;
    int emergencyCount() const;
};
```

### 4.3 `Intersection`
```cpp
struct Intersection {
    std::string intersectionName;
    std::vector<Road> roads;       // All incoming approaches
    int activeRoadId;              // Road currently receiving GREEN/YELLOW (-1 = all RED)
    int currentCycleTimeSec;       // Elapsed seconds in current cycle
};
```

---

## 5. How the Greedy Algorithm Interacts with Other Components

`GreedyScheduler` acts as the decision-making core between data ingestion (`TrafficDataManager`) and actuation/evaluation (`TrafficLightController` and `WaitingTimeAnalyzer`):

```mermaid
flowchart LR
    TDM["TrafficDataManager\n(Intersection, Road, Vehicle)"] -->|"const Intersection&"| GS["GreedyScheduler\n(computeRoadPriority, buildSchedule)"]
    GS -->|"SchedulePlan\n(ordered SignalPhasePlan[])"| TLC["TrafficLightController\n(executeCycle)"]
    GS -->|"SchedulePlan"| WTA["WaitingTimeAnalyzer\n(compare Fixed vs Greedy)"]
    TDM -->|"const Intersection&"| WTA
    TLC -->|"updates queues in Intersection&"| TDM
```

### Step-by-Step Interaction Contract
1. **Input (`TrafficDataManager` -> `GreedyScheduler`)**:
   `TrafficDataManager` supplies a validated `Intersection` containing each `Road` and its queued `Vehicle` list.
2. **Scheduling (`GreedyScheduler`)**:
   - Analyzes each road with a non-empty queue.
   - Inserts roads into a C++ STL `priority_queue` ordered by calculated priority.
   - Repeatedly selects the current highest-priority road while the green-time budget can accommodate its minimum green phase.
   - Allocates green time from the queued vehicles and road saturation flow, bounded by `[minGreenSeconds, maxGreenSeconds]`.
   - Packages selected roads and their expected queue clearances into an ordered `SchedulePlan`.
3. **Evaluation (`GreedyScheduler` + `TrafficDataManager` -> `WaitingTimeAnalyzer`)**:
   Before queues are mutated, `WaitingTimeAnalyzer::compare(intersection, plan, config)` compares a static round-robin baseline against the `SchedulePlan` to produce `StrategyComparison`.
4. **Actuation (`GreedyScheduler` -> `TrafficLightController` -> `Intersection`)**:
   `TrafficLightController::executeCycle(intersection, plan, yellowSeconds)` executes each `SignalPhasePlan` sequentially (`GREEN` -> `YELLOW` -> `RED`) and removes discharged `Vehicle` entries from `Road::vehicles`.

---

## 6. System Flowchart

![Real-Time Traffic Management System Flowchart](flowchart.png)

---

## 7. Team Implementation Guide

Each team member can pick up an independent `.cpp` file using the locked headers in `include/`:
- **Data Module** (`src/traffic_data.cpp`): Implements intersection creation, input loading, validation, and reporting.
- **Algorithm Module** (`src/greedy_algorithm.cpp`): Implements `computeRoadPriority()` and `buildSchedule()` with priority-queue selection.
- **Controller Module** (`src/traffic_light.cpp`): Implement phase transitions and queue dequeuing in `executeCycle()`.
- **Metrics Module** (`src/waiting_time.cpp`): Implement `evaluateFixedTime()`, `evaluateGreedy()`, and `compare()`.

## 8. Implemented Greedy Scheduler

### Priority formula

For each non-empty road, the scheduler calculates:

```text
priority = (queuedVehicles + arrivalRatePerMin) / saturationFlowPerSec
           + emergencyWeight * emergencyVehicleCount
```

The arrival rate represents expected vehicle-equivalent demand over the next minute. Dividing by saturation flow converts demand to estimated seconds of service workload. Every emergency vehicle adds the configured emergency bonus (1000 by default), so emergency demand strongly increases urgency. A higher score means a road should be served sooner.

### Priority queue and ties

Roads are inserted into an STL `std::priority_queue`; the scheduler repeatedly removes its highest-priority entry to create the ordered phases. For equal scores it prefers the road with the longest individual wait, then the lower road ID, lexicographically lower name, and original input order. This fully deterministic tie-breaker keeps distinct roads in the queue.

Each phase requests enough green time to clear its current queue at the road's saturation flow, bounded by the configured minimum and maximum. The highest-ranked roads are scheduled until the green budget cannot fit another minimum phase. Yellow clearance is counted only between phases.

### Complexity

For `R` roads with queued vehicles and `V` queued vehicles in total, analysis takes `O(V)`, priority-queue insertion and retrieval take `O(R log R)`, and extra space is `O(R)`. The complete scheduler therefore runs in `O(V + R log R)` time and `O(R)` extra space.

### Example schedule

For `tests/sample_input.txt`, the calculated order is Westbound, Northbound, Eastbound, Southbound. Rounded scores and phase allocations are:

```text
[GreedyScheduler] Planned phases: 4
  1. Road #4 [Westbound Road] priority=2045.45, green=19s, expected cleared=10, emergency=yes
  2. Road #1 [Northbound Road] priority=1041.00, green=16s, expected cleared=8, emergency=no
  3. Road #3 [Eastbound Road] priority=1021.11, green=10s, expected cleared=3, emergency=yes
  4. Road #2 [Southbound Road] priority=26.00, green=10s, expected cleared=5, emergency=no
  Green: 55s, Yellow: 9s, Cycle: 64s
```

Build and run the focused scheduler tests:

```bash
g++ -std=c++17 -Wall -Wextra -Werror -Iinclude tests/test_greedy_scheduler.cpp src/greedy_algorithm.cpp src/traffic_data.cpp -o test_greedy_scheduler
./test_greedy_scheduler
```

The `TrafficLightController` executes the scheduled roads sequentially, displaying all road states at each transition and discharging vehicles according to each phase's allocated green duration and the road's saturation flow. It permits at most one non-RED road at a time, which is conservative because the current road model does not encode compatible turning movements. The `WaitingTimeAnalyzer` remains a separate unfinished component.
