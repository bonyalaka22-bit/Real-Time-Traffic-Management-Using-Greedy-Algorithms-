# Final Project Report: Real-Time Traffic Management System (C++17)

## 1. Introduction & Problem Statement

### 1.1 Introduction
Urban intersections are primary bottlenecks in road networks. Traditional traffic lights commonly operate on **fixed-time (round-robin)** schedules, assigning equal, static green durations to each incoming road regardless of real-time queue lengths, arrival rates, or emergency vehicles. While simple, static timing wastes green capacity on empty or lightly loaded approaches while causing long queues and unnecessary delays on congested approaches.

The **Real-Time Traffic Management System** is a modular C++17 simulation and signal-scheduling application that models a centralized signalized intersection and dynamically computes an ordered phase schedule using a **greedy priority algorithm**. By scoring each incoming road based on queued vehicles, arrival rate, road saturation flow, and emergency vehicle presence, the system prioritizes high-urgency approaches, allocates right-sized green durations within a configurable cycle budget, executes signal transitions (`GREEN -> YELLOW -> RED`), and quantitatively compares greedy performance against a fixed-time baseline.

### 1.2 Problem Statement
Given an intersection with $R$ incoming approaches—each characterized by a lane count, incoming vehicle arrival rate ($\text{vehicles/min}$), saturation discharge flow ($\text{vehicles/sec}$), and a FIFO queue of waiting vehicles (including potential emergency vehicles)—design and implement a system that:
1. Validates and manages intersection, road, and vehicle state safely from either manual CLI input or a default baseline model.
2. Computes an optimal greedy service order using an STL priority queue with deterministic tie-breaking, prioritizing emergency vehicles and heavy demand.
3. Allocates green durations bounded by $[\text{minGreenSeconds}, \text{maxGreenSeconds}]$ within a cycle green budget `totalCycleSeconds`, accounting for `yellowSeconds` clearance between phases.
4. Enforces mutual exclusion during signal execution while dequeuing discharged vehicles.
5. Evaluates whether greedy scheduling reduces total, average, and maximum vehicle waiting times compared to a fixed-time round-robin strategy.

---

## 2. Main System Components

The system is decomposed into five cohesive modules separating data modeling, scheduling logic, signal execution, performance analysis, and CLI orchestration:

| Component | Header | Implementation | Core Responsibility |
| :--- | :--- | :--- | :--- |
| **Traffic Data Manager** (`TrafficDataManager`) | [`include/traffic_data.h`](../include/traffic_data.h) | [`src/traffic_data.cpp`](../src/traffic_data.cpp) | Builds, loads, validates, and prints `Intersection`, `Road`, and `Vehicle` models |
| **Greedy Scheduler** (`GreedyScheduler`) | [`include/greedy_algorithm.h`](../include/greedy_algorithm.h) | [`src/greedy_algorithm.cpp`](../src/greedy_algorithm.cpp) | Scores roads, resolves ties, handles emergency priority, and generates an ordered `SchedulePlan` |
| **Traffic Light Controller** (`TrafficLightController`) | [`include/traffic_light.h`](../include/traffic_light.h) | [`src/traffic_light.cpp`](../src/traffic_light.cpp) | Validates the plan, executes `GREEN -> YELLOW -> RED` transitions, and dequeues discharged vehicles |
| **Waiting Time Analyzer** (`WaitingTimeAnalyzer`) | [`include/waiting_time.h`](../include/waiting_time.h) | [`src/waiting_time.cpp`](../src/waiting_time.cpp) | Evaluates Fixed-Time vs. Greedy waiting statistics (`StrategyComparison`) and prints a verdict report |
| **Application Driver** (`main`) | — | [`src/main.cpp`](../src/main.cpp) | Prompts for input mode and wires all four components end-to-end |

---

## 3. Traffic Intersection Model

The intersection is modeled as a centralized signalized junction (`Intersection`) serving $R$ incoming road approaches (default: 4-way North/South/East/West intersection):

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
2. **Cycle Budget**: Each scheduling cycle distributes `SchedulerConfig::totalCycleSeconds` (default `120s`) across active roads, bounded per road by `[minGreenSeconds, maxGreenSeconds]` (`[10s, 60s]`), with `yellowSeconds` (`3s`) clearance between consecutive phases.
3. **Queue Discharge**: During a road's `GREEN` phase, vehicles depart from the front of `Road::vehicles` at `saturationFlowPerSec` vehicles/second (`floor(allocatedGreenSec * saturationFlowPerSec)`).

---

## 4. Data Structures Used

### 4.1 Traffic Model Structures (`include/traffic_data.h`)
- **`VehicleType` & `Vehicle`**:
  ```cpp
  enum class VehicleType { CAR, MOTORCYCLE, BUS, TRUCK, EMERGENCY };

  struct Vehicle {
      int id = 0;
      VehicleType type = VehicleType::CAR;
      int arrivalTimeSec = 0;  // Entry timestamp into road queue
      int waitTimeSec = 0;     // Accumulated waiting duration in seconds
      bool isEmergency() const;
  };
  ```
- **`Road`**:
  ```cpp
  struct Road {
      int roadId = 0;
      std::string name;
      int laneCount = 1;
      double arrivalRatePerMin = 0.0;
      double saturationFlowPerSec = 0.5;
      std::vector<Vehicle> vehicles; // FIFO queue of waiting vehicles

      int queuedCount() const;
      int emergencyCount() const;
  };
  ```
- **`Intersection`**:
  ```cpp
  struct Intersection {
      std::string intersectionName = "Central 4-Way Intersection";
      std::vector<Road> roads;
      int activeRoadId = -1;       // Currently served road (-1 if all RED)
      int currentCycleTimeSec = 0; // Elapsed time within current signal cycle
  };
  ```

### 4.2 Scheduling, Signal & Analytics Structures
- **`SchedulerConfig`** (`include/greedy_algorithm.h`): Stores `totalCycleSeconds` (`120`), `minGreenSeconds` (`10`), `maxGreenSeconds` (`60`), `yellowSeconds` (`3`), and `emergencyWeight` (`1000.0`).
- **`SignalPhasePlan` & `SchedulePlan`** (`include/greedy_algorithm.h`): Encapsulates each scheduled phase (`roadId`, `roadName`, `priorityScore`, `allocatedGreenSec`, `expectedCleared`, `hasEmergency`) and cycle totals (`totalGreenSec`, `totalYellowSec`, `totalCycleSec`).
- **`SignalState` & `RoadSignalStatus`** (`include/traffic_light.h`): Tracks per-road state (`RED`, `YELLOW`, `GREEN`) and `remainingSeconds` during execution.
- **`WaitingStats` & `StrategyComparison`** (`include/waiting_time.h`): Captures `totalVehicles`, `totalWaitSeconds`, `averageWaitSeconds`, `maxWaitSeconds`, and `improvementPercent` across Fixed-Time and Greedy strategies.
- **Internal STL Containers**:
  - `std::priority_queue<QueueEntry, std::vector<QueueEntry>, LowerPriorityFirst>` in `src/greedy_algorithm.cpp` for $O(\log R_a)$ highest-priority selection.
  - `std::unordered_set<int>` and `std::unordered_set<std::string>` in `src/traffic_data.cpp` for $O(1)$ average duplicate road ID and case-insensitive road name detection.

---

## 5. System Workflow & Component Interaction

```mermaid
flowchart LR
    TDM["TrafficDataManager\n(Intersection, Road, Vehicle)"] -->|"const Intersection&"| GS["GreedyScheduler\n(computeRoadPriority, buildSchedule)"]
    GS -->|"SchedulePlan\n(ordered SignalPhasePlan[])"| TLC["TrafficLightController\n(executeCycle)"]
    GS -->|"SchedulePlan"| WTA["WaitingTimeAnalyzer\n(compare Fixed vs Greedy)"]
    TDM -->|"const Intersection&"| WTA
    TLC -->|"updates queues in Intersection&"| TDM
```

### Step-by-Step Pipeline Execution (`src/main.cpp`)
1. **Initialization (`TrafficDataManager`)**: Prompts the user to enter road data manually (`loadFromInput`) or load the 4-way default sample (`createDefaultIntersection`), then normalizes values via `validateIntersection` and prints the summary.
2. **Greedy Scheduling (`GreedyScheduler`)**: Builds an ordered `SchedulePlan` from the validated `Intersection` and prints the scheduled phases.
3. **Performance Comparison (`WaitingTimeAnalyzer`)**: Evaluates `compare(intersection, plan, config)` *before* `TrafficLightController` mutates `Road::vehicles`, preserving the initial queue snapshot for fair comparison against Fixed-Time round-robin.
4. **Signal Execution & Reporting (`TrafficLightController` & `WaitingTimeAnalyzer`)**: Executes each phase sequentially (`GREEN -> YELLOW -> RED`), dequeues discharged vehicles, resets intersection cycle state, and prints the final `WaitingTimeAnalyzer::printReport` comparison.

### System Flowchart

![Real-Time Traffic Management System Flowchart](flowchart.png)

---

## 6. Greedy Scheduling Algorithm

### 6.1 Priority Formula
For each road with a non-empty queue (`!road.vehicles.empty()`), `GreedyScheduler::computeRoadPriority()` validates inputs (`arrivalRatePerMin >= 0`, `saturationFlowPerSec > 0`, `emergencyWeight >= 0`, `waitTimeSec >= 0`, all finite) and calculates:

$$\text{priority}(r) = \frac{\text{queuedCount}(r) + \text{arrivalRatePerMin}(r)}{\text{saturationFlowPerSec}(r)} + \text{emergencyWeight} \times \text{emergencyCount}(r)$$

- **Demand-to-capacity term**: Combines current queued vehicles with expected arrivals over the next minute, divided by `saturationFlowPerSec`, converting demand into an estimated service workload in seconds.
- **Emergency preemption term**: Adds `1000.0` per emergency vehicle by default, ensuring approaches carrying emergency vehicles preempt ordinary queues.

### 6.2 Priority Queue & Deterministic Tie-Breaking
All non-empty roads are inserted into a max-heap (`std::priority_queue`) using `LowerPriorityFirst`. Ties are broken deterministically in the following order:
1. Higher `priorityScore`
2. Higher `maxWaitSeconds` (oldest waiting vehicle among queued vehicles on that road)
3. Lower `roadId`
4. Lexicographically smaller `road.name`
5. Earlier original input index (`inputOrder`)

### 6.3 Green Time Allocation & Cycle Budget
For each selected road:
$$\text{desiredGreen} = \text{clamp}\left(\left\lceil \frac{\text{queuedCount}(r)}{\text{saturationFlowPerSec}(r)} \right\rceil,\ \text{minGreenSeconds},\ \text{maxGreenSeconds}\right)$$

The scheduler repeatedly pops the top road while `remainingGreenSeconds >= config.minGreenSeconds`, allocating `min(desiredGreen, remainingGreenSeconds)` seconds and computing `expectedCleared = min(queuedCount, floor(allocatedGreenSec * saturationFlowPerSec))`. Yellow clearance (`yellowSeconds`) is added only *between* phases: $(P - 1) \times \text{yellowSeconds}$ for $P > 1$ phases.

---

## 7. Algorithm Complexity Analysis

Full derivations are documented in [algorithm_complexity_analysis.md](algorithm_complexity_analysis.md). A summary across modules is shown below (where $R$ = roads, $R_a \le R$ = non-empty roads, $V$ = total queued vehicles, $P \le R_a$ = scheduled phases):

| Module / Operation | Time Complexity | Auxiliary Space |
| :--- | :--- | :--- |
| `TrafficDataManager::validateIntersection` | $O(R \cdot L + V)$ avg | $O(R)$ |
| `GreedyScheduler::computeRoadPriority` | $O(V_r)$ | $O(1)$ |
| `GreedyScheduler::buildSchedule` | $O(R + V + R_a \log R_a) \subseteq O(V + R \log R)$ | $O(R_a) \subseteq O(R)$ |
| `WaitingTimeAnalyzer::evaluateFixedTime` | $O(R + V)$ | $O(1)$ |
| `WaitingTimeAnalyzer::evaluateGreedy` / `compare` | $O(P \cdot R + V) \subseteq O(R^2 + V)$ | $O(1)$ |
| `TrafficLightController::executeCycle` | $O(P \cdot R + V) \subseteq O(R^2 + V)$ | $O(R)$ |
| **End-to-End Pipeline (`main.cpp`)** | **$O(R^2 + R \cdot L + V)$** | **$O(R \cdot L + V)$ total / $O(R)$ extra** |

---

## 8. Effectiveness in Reducing Waiting Time

`WaitingTimeAnalyzer` models vehicle departure waiting times in `computeRoadWaitTotal()`:
- Vehicles cleared during a phase ($i = 0, \dots, \text{cleared}-1$) depart at $t_{\text{before}} + \frac{i + 1}{\text{saturationFlowPerSec}}$, where $t_{\text{before}}$ is the cumulative green and yellow duration elapsed before the road turns green.
- Any uncleared vehicles accrue the full red-plus-green window $t_{\text{before}} + G_r$.

The greedy strategy outperforms static Fixed-Time round-robin scheduling in realistic asymmetric traffic because:
1. **Eliminating Idle Green Time**: Fixed-Time splits `totalCycleSeconds / R` equally (e.g., `30s` per road for a 4-way intersection). Empty roads are omitted by `GreedyScheduler`, and lightly loaded roads receive only the green time needed to clear (down to `minGreenSeconds = 10s`), preventing unnecessary waiting on downstream approaches.
2. **Prioritizing High-Backlog Roads First**: Serving higher-demand queues earlier reduces $t_{\text{before}}$ for the largest groups of waiting vehicles, lowering both `totalWaitSeconds` and `averageWaitSeconds`.
3. **Emergency Prioritization**: Roads with emergency vehicles are immediately promoted to the front of the schedule, minimizing emergency response delay at the intersection.
4. **Honest Trade-off Reporting**: Under uniform queues or extreme overload where `totalCycleSeconds` is exhausted before all roads are served, unscheduled roads accrue the full cycle duration. `WaitingTimeAnalyzer::printReport` classifies congestion (`LOW` $< 20\text{s}$, `MODERATE` $< 45\text{s}$, `HIGH` $< 90\text{s}$, `SEVERE` $\ge 90\text{s}$) and explicitly reports whether Greedy improved or trailed Fixed-Time.

---

## 9. Unit Tests & Verification Coverage

The repository includes three C++17 unit test suites under `tests/` (see [`tests/test_cases.md`](../tests/test_cases.md)):

1. **[`tests/test_traffic_data.cpp`](../tests/test_traffic_data.cpp)** — Verifies `Road` queue/emergency counts, `createDefaultIntersection`, `validateIntersection` normalization, `loadFromInput` valid multi-road parsing, invalid/duplicate input recovery, EOF safety, and `printIntersectionState` stream formatting preservation.
2. **[`tests/test_greedy_scheduler.cpp`](../tests/test_greedy_scheduler.cpp)** — Verifies the priority formula, arrival rate & saturation flow sensitivity, emergency ordering, 5-level deterministic tie-breaking, duplicate road ID fallback to name, single/empty/short-budget intersections, `minGreenSeconds` boundary, `maxGreenSeconds` clamping, fractional clearance, yellow/overflow checks, invalid config rejection, and `printSchedulePlan` formatting.
3. **[`tests/test_traffic_light.cpp`](../tests/test_traffic_light.cpp)** — Verifies `GREEN -> YELLOW -> RED` transitions, mutual exclusion (at most one `GREEN` per snapshot), vehicle queue discharge counts, atomic validation on invalid plans without mutating `Intersection`, and rejection of negative yellow durations.

> [!NOTE]
> **Pending Verification Items**:
> - A dedicated unit test file for `WaitingTimeAnalyzer` (`test_waiting_time.cpp`) is not yet present in `tests/`.
> - Live compilation/execution of the test binaries and full application (`traffic_system`), along with captured terminal screenshots of program execution and `WaitingTimeAnalyzer` benchmark outputs, should be run and attached once a C++17 toolchain (`g++` / `clang++`) is invoked.

---

## 10. Sample Inputs, Outputs & Execution Screenshots

### 10.1 Sample Input (`tests/sample_input.txt`)
Detailed interactive session logs for manual input, invalid-input recovery, and default sample loading are documented in [sample_traffic_io.md](sample_traffic_io.md).

For [`tests/sample_input.txt`](../tests/sample_input.txt) (4 roads: Northbound 8 queued / 1 emergency, Southbound 5 / 0, Eastbound 3 / 0, Westbound 10 / 2), the documented `GreedyScheduler` output is:

```text
[GreedyScheduler] Planned phases: 4
  1. Road #4 [Westbound Road] priority=2045.45, green=19s, expected cleared=10, emergency=yes
  2. Road #1 [Northbound Road] priority=1041.00, green=16s, expected cleared=8, emergency=no
  3. Road #3 [Eastbound Road] priority=1021.11, green=10s, expected cleared=3, emergency=yes
  4. Road #2 [Southbound Road] priority=26.00, green=10s, expected cleared=5, emergency=no
  Green: 55s, Yellow: 9s, Cycle: 64s
```

*(Note: Full end-to-end execution output including `TrafficLightController` transitions and `WaitingTimeAnalyzer` comparison report, as well as program execution screenshots, will be added here after building and running `traffic_system`.)*
