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
   - Calls `computeRoadPriority(road, config)` for every `Road` with queued or emergency vehicles.
   - Sorts roads in descending greedy priority order (emergency vehicles preempt via `emergencyWeight`, followed by high queue density and arrival rate).
   - Allocates `allocatedGreenSec` per road within `[minGreenSeconds, maxGreenSeconds]` and packages the ordered list into a `SchedulePlan`.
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
- **Data Module** (`src/traffic_data.cpp`): Implement interactive/sensor vehicle loading in `loadFromInput()`.
- **Algorithm Module** (`src/greedy_algorithm.cpp`): Implement `computeRoadPriority()` and `buildSchedule()`.
- **Controller Module** (`src/traffic_light.cpp`): Implement phase transitions and queue dequeuing in `executeCycle()`.
- **Metrics Module** (`src/waiting_time.cpp`): Implement `evaluateFixedTime()`, `evaluateGreedy()`, and `compare()`.
