# Algorithm Complexity & Data Structures Analysis

This document provides a detailed time and space complexity analysis of the **Real-Time Traffic Management System** across all modules, along with an evaluation of the data structures used and the algorithmic effectiveness of the greedy scheduler in reducing vehicle waiting time.

---

## 1. Notation & Input Parameters

To analyze every module consistently, we define the following parameters:

| Symbol | Meaning | Code Reference |
| :--- | :--- | :--- |
| $R$ | Total number of incoming roads at the intersection | `intersection.roads.size()` |
| $R_a$ | Number of active (non-empty) roads with at least one queued vehicle ($0 \le R_a \le R$) | `!road.vehicles.empty()` |
| $V_r$ | Number of queued vehicles on road $r$ | `road.vehicles.size()` |
| $V$ | Total queued vehicles across all roads ($V = \sum_{r=1}^{R} V_r$) | Sum of `road.queuedCount()` |
| $P$ | Number of scheduled phases in `SchedulePlan` ($0 \le P \le R_a$) | `plan.phases.size()` |
| $L$ | Maximum string length of road or intersection names | `road.name`, `intersection.intersectionName` |

Note: Interactive manual entry in `TrafficDataManager::loadFromInput()` enforces $1 \le R \le 50$ (`kMaxRoadsPerIntersection`) and $0 \le V_r \le 10000$ (`kMaxWaitingVehiclesPerRoad`), though `GreedyScheduler`, `TrafficLightController`, and `WaitingTimeAnalyzer` accept arbitrary `Intersection` structs constructed in memory.

---

## 2. Data Structures Used & Design Rationale

### 2.1 Domain & Pipeline Data Structures

| Data Structure | Underlying Representation | Role in System | Complexity / Notes |
| :--- | :--- | :--- | :--- |
| `Vehicle` (`include/traffic_data.h`) | Plain `struct` (`id`, `type`, `arrivalTimeSec`, `waitTimeSec`) | Represents one vehicle in a road queue; `type == VehicleType::EMERGENCY` flags preemption urgency | Fixed size $O(1)$ per vehicle; `isEmergency()` is $O(1)$ |
| `Road` (`include/traffic_data.h`) | `struct` containing `std::vector<Vehicle> vehicles` | Models one incoming approach with lane count, arrival rate, saturation flow, and FIFO queue | `queuedCount()` is $O(1)$; `emergencyCount()` scans `vehicles` in $O(V_r)$; `erase()` from front is $O(V_r)$ |
| `Intersection` (`include/traffic_data.h`) | `struct` containing `std::vector<Road> roads` | Aggregates all approaches, `activeRoadId`, and `currentCycleTimeSec` | Sequential iteration is $O(R)$; lookup by `roadId` in controller/analyzer is $O(R)$ |
| `SchedulerConfig` (`include/greedy_algorithm.h`) | Plain `struct` | Configures `totalCycleSeconds` (120s), `minGreenSeconds` (10s), `maxGreenSeconds` (60s), `yellowSeconds` (3s), `emergencyWeight` (1000.0) | $O(1)$ space |
| `SignalPhasePlan` & `SchedulePlan` (`include/greedy_algorithm.h`) | `struct` + `std::vector<SignalPhasePlan>` | Immutable ordered output passed from `GreedyScheduler` to `TrafficLightController` and `WaitingTimeAnalyzer` | Stores $P \le R_a$ phases; $O(P)$ space |
| `RoadSignalStatus` (`include/traffic_light.h`) | `std::vector<RoadSignalStatus>` | Runtime signal snapshot (`RED`, `YELLOW`, `GREEN`, `remainingSeconds`) per road during `executeCycle()` | $O(R)$ space |
| `WaitingStats` & `StrategyComparison` (`include/waiting_time.h`) | Plain `struct`s | Holds Fixed-Time vs. Greedy waiting metrics and `improvementPercent` | $O(1)$ space |

### 2.2 Algorithmic Containers

1. **`std::priority_queue<QueueEntry, std::vector<QueueEntry>, LowerPriorityFirst>`** (`src/greedy_algorithm.cpp`)
   - Implemented as a binary max-heap over a contiguous `std::vector<QueueEntry>`.
   - Each `QueueEntry` holds a non-owning pointer `const Road*`, precomputed `priorityScore`, `maxWaitSeconds`, `emergencyCount`, `desiredGreenSeconds`, and `inputOrder`.
   - Using `const Road*` avoids deep-copying `std::vector<Vehicle>` during heap swaps, keeping heap operations lightweight ($O(1)$ per swap, $O(\log R_a)$ per `push`/`pop`).
   - The custom comparator `LowerPriorityFirst` provides a strict weak ordering with 5 deterministic levels (`priorityScore` descending $\rightarrow$ `maxWaitSeconds` descending $\rightarrow$ `roadId` ascending $\rightarrow$ `name` ascending $\rightarrow$ `inputOrder` ascending).

2. **`std::unordered_set<int>` & `std::unordered_set<std::string>`** (`src/traffic_data.cpp`)
   - Used in `loadFromInput()` and `validateIntersection()` to detect duplicate road IDs and case-insensitive duplicate road names in $O(1)$ average time per insertion/lookup.

3. **FIFO Queue Trade-off (`std::vector<Vehicle>` vs. `std::deque<Vehicle>`)**
   - `Road::vehicles` uses `std::vector<Vehicle>`, which gives contiguous cache-friendly iteration during `analyzeRoad()`, `emergencyCount()`, and `validateIntersection()`.
   - When `TrafficLightController::executeCycle()` dequeues `discharged` vehicles from the front via `road.vehicles.erase(begin, begin + discharged)`, shifting remaining elements takes $O(V_r)$ time. Switching `Road::vehicles` to `std::deque<Vehicle>` would make front-popping $O(\text{discharged})$ at the cost of non-contiguous storage, though for typical single-intersection queues ($V_r \le 10^4$) `std::vector` remains fast.

---

## 3. Per-Module Time & Space Complexity

### 3.1 `TrafficDataManager` (`src/traffic_data.cpp`)

| Function | Time Complexity | Auxiliary Space | Explanation |
| :--- | :--- | :--- | :--- |
| `Road::queuedCount()` | $O(1)$ | $O(1)$ | Returns `vehicles.size()`. |
| `Road::emergencyCount()` | $O(V_r)$ | $O(1)$ | Linear scan over `road.vehicles`. |
| `createDefaultIntersection()` | $O(1)$ | $O(1)$ | Fixed 4 roads and 19 vehicles. |
| `loadFromInput()` | $O(R \cdot L + V)$ avg ($O(R^2 \cdot L + V)$ worst-case hash collisions) | $O(R \cdot L + V)$ | Reads $R$ roads, checks duplicate IDs/names in `unordered_set`, builds `std::vector<Vehicle>` of size $V_r$ per road. |
| `validateIntersection()` | $O(R \cdot L + V)$ avg | $O(R)$ | Normalizes every road and every vehicle; `nextRoadId` advances monotonically at most $R$ times across the entire outer loop (amortized $O(1)$ per road). |
| `printIntersectionState()` | $O(R + V)$ | $O(1)$ | Iterates over all $R$ roads and calls `emergencyCount()` ($O(V_r)$) for each. |

### 3.2 `GreedyScheduler` (`src/greedy_algorithm.cpp`)

Let's trace `GreedyScheduler::buildSchedule()` step by step:

1. **`validateConfig(config)`**: $O(1)$ time, $O(1)$ space.
2. **Road Analysis & Heap Construction**:
   - Loops over all $R$ roads (`for i = 0 .. R - 1`).
   - Empty roads are skipped in $O(1)$.
   - For each of the $R_a$ non-empty roads, `analyzeRoad()` scans `road.vehicles` once ($O(V_r)$) to find `maxWaitSeconds` and `emergencyCount`, then computes `priorityScore` in $O(1)$.
   - Pushes one `QueueEntry` into `roadsByPriority` (`std::priority_queue`): $O(\log R_a)$ per push.
   - Across all roads: $O\left(R + \sum_{r=1}^{R} V_r + R_a \log R_a\right) = O(V + R_a \log R_a)$ (assuming $R_a$ dominates or adding $R$ when many roads are empty: $O(R + V + R_a \log R_a)$).
3. **Greedy Phase Selection**:
   - Pops highest-priority entries from `roadsByPriority` until the queue is empty or `remainingGreenSeconds < config.minGreenSeconds`.
   - At most $R_a$ pops, each $O(\log R_a)$, plus $O(1)$ phase construction (`estimateClearedVehicles` uses closed-form `std::floor`).
   - Total for selection loop: $O(P \log R_a) \subseteq O(R_a \log R_a)$.
4. **Yellow & Cycle Accounting**: $O(1)$ time.

| Function | Time Complexity | Auxiliary Space |
| :--- | :--- | :--- |
| `computeRoadPriority()` | $O(V_r)$ | $O(1)$ |
| `buildSchedule()` | $O(R + V + R_a \log R_a)$ (simplified: $O(V + R \log R)$ when $R \ge 1$) | $O(R_a) \subseteq O(R)$ for heap + `SchedulePlan::phases` |
| `printSchedulePlan()` | $O(P)$ | $O(1)$ |

### 3.3 `WaitingTimeAnalyzer` (`src/waiting_time.cpp`)

| Function | Time Complexity | Auxiliary Space | Notes |
| :--- | :--- | :--- | :--- |
| `computeRoadWaitTotal()` | $O(\text{cleared}) \subseteq O(V_r)$ | $O(1)$ | Iterates `i = 0 .. cleared - 1` summing departure times; remaining `uncleared` vehicles are computed in $O(1)$. |
| `evaluateFixedTime()` | $O(R + V)$ | $O(1)$ | Single pass over all $R$ roads, calling `computeRoadWaitTotal()` once per road. |
| `evaluateGreedy()` | $O(P \cdot R + V) \subseteq O(R^2 + V)$ | $O(1)$ | For each of $P$ phases, scans `intersection.roads` ($O(R)$) and computes road wait ($O(V_r)$); then checks each of $R$ roads against `plan.phases` ($O(R \cdot P)$) for unscheduled roads. |
| `compare()` | $O(P \cdot R + V) \subseteq O(R^2 + V)$ | $O(1)$ | Calls `evaluateFixedTime()` followed by `evaluateGreedy()`. |
| `printReport()` | $O(1)$ | $O(1)$ | Formats summary metrics to `std::cout`. |

*Optimization Note*: Replacing the linear road scan inside `evaluateGreedy()` with a temporary `std::unordered_map<int, const Road*>` (or `std::unordered_set<int>` for scheduled IDs) would reduce `evaluateGreedy()` from $O(P \cdot R + V)$ to $O(R + V)$ average time with $O(R)$ extra space. Because $R \le 50$ in standard intersection configurations, the current $O(R^2)$ lookup overhead is negligible in practice.

### 3.4 `TrafficLightController` (`src/traffic_light.cpp`)

1. **Up-Front Validation Pass**: Iterates through all $P$ phases and calls `findRoadIndex()` (linear scan over `intersection.roads`), taking $O(P \cdot R)$ time. This guarantees atomic failure—if any phase is invalid, `intersection` is not modified.
2. **Status Initialization**: Allocates `std::vector<RoadSignalStatus> statuses(R)` ($O(R)$ time and space) and prints initial all-`RED` status ($O(R)$).
3. **Phase Execution Loop**: For each of $P$ phases:
   - `findRoadIndex()`: $O(R)$.
   - Resets all $R$ statuses to `RED`, updates active road to `GREEN`, prints status: $O(R)$.
   - Discharges vehicles via `road.vehicles.erase(begin, begin + discharged)`: $O(V_r)$ worst case (shifts remaining vehicles).
   - Updates status to `YELLOW` and prints status: $O(R)$.
   - Updates status to `RED` and prints status: $O(R)$.

| Function | Time Complexity | Auxiliary Space |
| :--- | :--- | :--- |
| `toString()` | $O(1)$ | $O(1)$ |
| `executeCycle()` | $O(P \cdot R + V) \subseteq O(R^2 + V)$ | $O(R)$ |

---

## 4. End-to-End Pipeline Complexity

Combining all stages in `src/main.cpp`:

| Pipeline Stage | Time Complexity | Auxiliary Space |
| :--- | :--- | :--- |
| 1. `TrafficDataManager` (init/load + validate + print) | $O(R \cdot L + V)$ | $O(R \cdot L + V)$ (model storage) |
| 2. `GreedyScheduler::buildSchedule` + print | $O(R + V + R_a \log R_a)$ | $O(R_a)$ |
| 3. `WaitingTimeAnalyzer::compare` | $O(P \cdot R + V)$ | $O(1)$ |
| 4. `TrafficLightController::executeCycle` + `printReport` | $O(P \cdot R + V)$ | $O(R)$ |
| **Total End-to-End** | **$O(R^2 + R \cdot L + V)$** | **$O(R \cdot L + V)$ total / $O(R)$ beyond input** |

Because $R \log R \le R^2$, the scheduling step itself is $O(V + R \log R)$ while the linear `roadId` lookups in `WaitingTimeAnalyzer` and `TrafficLightController` contribute $O(P \cdot R) \le O(R^2)$. For typical intersections ($R = 4$ to $8$ approaches), $R^2$ is tiny and total runtime is linear in the number of queued vehicles $V$.

---

## 5. Effectiveness in Reducing Waiting Time

### 5.1 Why Fixed-Time Round-Robin Underperforms Under Skewed Load
In `WaitingTimeAnalyzer::evaluateFixedTime()`, every road receives an equal green window:

$$G_{\text{fixed}} = \text{clamp}\left(\left\lfloor \frac{\text{totalCycleSeconds}}{R} \right\rfloor,\ \text{minGreenSeconds},\ \text{maxGreenSeconds}\right)$$

With the default configuration (`totalCycleSeconds = 120`, `minGreenSeconds = 10`, `maxGreenSeconds = 60`, $R = 4$), every road receives $G_{\text{fixed}} = 30\text{ s}$ regardless of queue length:
- **Over-allocation on light roads**: A road with 3 vehicles at $0.45\text{ veh/s}$ clears in $\sim 7\text{ s}$, yet holds green (or forces subsequent roads to wait through a 30s slot's offset) in fixed round-robin order.
- **Blind ordering**: Fixed-time always serves `roads[0], roads[1], ..., roads[R-1]` in static index order. If `roads[3]` has 20 waiting vehicles or an emergency vehicle, it must wait through $3 \times (30 + 3) = 99\text{ s}$ of preceding phases before turning green.
- **Spillover under heavy load**: If a busy road needs more than $G_{\text{fixed}}$ seconds, its uncleared vehicles accrue the entire cycle window wait instead of finishing within the cycle.

### 5.2 Why the Greedy Priority Scheduler Reduces Average Wait Time
The greedy scheduler reduces waiting time through three mechanisms directly encoded in `src/greedy_algorithm.cpp`:

1. **Demand-to-Capacity Ordering (Smith's Rule Intuition)**
   - Without emergency vehicles, the priority score is:
     $$\text{score}(r) = \frac{q_r + \lambda_r}{\mu_r}$$
     where $q_r$ is `queuedCount()`, $\lambda_r$ is `arrivalRatePerMin`, and $\mu_r$ is `saturationFlowPerSec`.
   - Roads with larger pending demand and lower discharge rate (i.e., higher estimated service workload in seconds, or urgent backlog) are served earlier in the cycle.
   - Because vehicles on a road served at offset $t_{\text{before}}$ each wait $t_{\text{before}} + (i+1)/\mu_r$, placing roads that clear larger queues earlier prevents large groups of waiting vehicles from accumulating the red delays of smaller or less congested approaches.

2. **Right-Sized Green Phase Allocation**
   - Instead of fixed $30\text{ s}$ slices, each phase requests only:
     $$G_{\text{desired}}(r) = \text{clamp}\left(\left\lceil \frac{q_r}{\mu_r} \right\rceil,\ G_{\min},\ G_{\max}\right)$$
   - Lightly loaded roads only consume $G_{\min} = 10\text{ s}$ (instead of $30\text{ s}$), shrinking total cycle time and allowing subsequent roads to turn green sooner.
   - Empty roads (`road.vehicles.empty()`) are skipped completely, eliminating wasted green/yellow phases.

3. **Emergency Preemption**
   - Each emergency vehicle adds `emergencyWeight` ($1000.0$ by default) to the road's priority score, guaranteeing emergency approaches jump to the front of the priority queue ahead of non-emergency traffic.

### 5.3 Trade-offs & Edge Cases
- **When Fixed-Time can tie or beat Greedy (`WaitingTimeAnalyzer::printReport` handles this explicitly)**:
  - **Budget Exhaustion / Starvation**: If $R$ is large or multiple high-priority roads consume the entire `totalCycleSeconds` budget (`120s`), lower-priority roads receive no green phase in that cycle. In `WaitingTimeAnalyzer::evaluateGreedy()`, every vehicle on an unscheduled road is charged the full elapsed cycle duration, which can raise `maxWaitSeconds` or even average wait if an unscheduled road has many low-priority vehicles (though tie-breaking by `maxWaitSeconds` helps mitigate starvation across equal scores).
  - **Uniform / Symmetric Queues**: When all roads have nearly identical queue sizes, arrival rates, and saturation flows, and $q_r / \mu_r \approx \text{totalCycleSeconds}/R$, Fixed-Time and Greedy converge to similar waiting times.
  - **Yellow-Only Minimum Overhead**: When `queuedCount()` is small, `minGreenSeconds` (`10s`) ensures a road isn't starved of clearance time, though `evaluateFixedTime()` may assign larger slices if `totalCycleSeconds / R > minGreenSeconds`.
