# Test Cases and System Verification Results

## 1. Unit Test Suites

### Traffic Data Manager (`tests/test_traffic_data.cpp`)
- Road queue and emergency-vehicle counts.
- Default 4-way intersection data (`19` vehicles, `1` emergency).
- Normalization of invalid road, vehicle, and intersection values.
- Manual input, duplicate ID/name rejection, invalid input recovery, and EOF safety.
- Printed intersection summaries and stream format preservation.

```bash
g++ -std=c++17 -Wall -Wextra -Werror -Iinclude tests/test_traffic_data.cpp src/traffic_data.cpp -o test_traffic_data
./test_traffic_data
```
**Result**: `All TrafficDataManager unit tests passed!`

---

### Greedy Scheduler (`tests/test_greedy_scheduler.cpp`)
- Priority scoring from queued vehicles, arrival rate, saturation flow, and emergency vehicles.
- Greedy ordering across roads with different priorities.
- Deterministic tie-breaking by longest wait, road ID, road name, and input order.
- Single road, empty intersection, and zero-queue edge cases.
- Minimum and maximum green allocation, insufficient budget, and fractional clearances.
- Yellow intervals, cycle-duration overflow, and invalid configuration rejection.
- Formatted schedule output and stream state preservation.

```bash
g++ -std=c++17 -Wall -Wextra -Werror -Iinclude tests/test_greedy_scheduler.cpp src/greedy_algorithm.cpp src/traffic_data.cpp -o test_greedy_scheduler
./test_greedy_scheduler
```
**Result**: `All GreedyScheduler unit tests passed!`

---

### Traffic Light Controller (`tests/test_traffic_light.cpp`)
- Sequential `GREEN -> YELLOW -> RED` transitions and mutual exclusion (at most one `GREEN` road per snapshot).
- Vehicle queue discharge proportional to `allocatedGreenSec * saturationFlowPerSec`.
- Atomic rejection of invalid phase plans without mutating `Intersection`.
- Rejection of negative yellow durations.

```bash
g++ -std=c++17 -Wall -Wextra -Werror -Iinclude tests/test_traffic_light.cpp src/traffic_light.cpp src/traffic_data.cpp -o test_traffic_light
./test_traffic_light
```
**Result**: `All TrafficLightController unit tests passed!`

---

### Waiting Time Analyzer (`tests/test_waiting_time.cpp`)
- Empty intersection and all-zero-queue handling (`maxWaitSeconds == 0`, `averageWaitSeconds == 0.0`).
- Single-vehicle consistency (`maxWaitSeconds` matches actual departure time).
- Partial clearance and unscheduled road wait calculation under cycle budget exhaustion.
- Disambiguation of duplicate `roadId`s using `roadName`.
- Invalid timing config and non-positive saturation flow rejection.
- Report formatting and stream state preservation.

```bash
g++ -std=c++17 -Wall -Wextra -Werror -Iinclude tests/test_waiting_time.cpp src/waiting_time.cpp src/greedy_algorithm.cpp src/traffic_data.cpp -o test_waiting_time
./test_waiting_time
```
**Result**: `All WaitingTimeAnalyzer unit tests passed!`

---

## 2. End-to-End System Integration Tests (`tests/test_system_integration.cpp`)

Integrates `TrafficDataManager`, `GreedyScheduler`, `WaitingTimeAnalyzer`, and `TrafficLightController` across 7 automated end-to-end test scenarios:

1. **Default 4-Way Intersection Pipeline**: Verifies emergency road preemption (`Eastbound Road` #3 first), full priority ordering (`#3 -> #4 -> #1 -> #2`), signal mutual exclusion, complete clearance (`19 -> 0` vehicles), and `59.26%` average wait reduction.
2. **Manual CLI Input (`tests/sample_input.txt`)**: Verifies `loadFromInput()` -> `validateIntersection()` -> `buildSchedule()` (`55s` green, `9s` yellow, `64s` cycle) -> `compare()` (`51.65%` reduction) -> `executeCycle()` (`26 -> 0` vehicles).
3. **Asymmetric Empty Approaches**: Skips 2 empty roads, serves `Heavy West` (`24s`) before `Light East` (`10s`), achieving `> 75%` wait reduction.
4. **Emergency Preemption Over Heavy Backlog**: `Ambulance Lane` (`1` emergency vehicle) preempts `Commuter Artery` (`25` regular vehicles).
5. **Heavy Congestion & Multi-Cycle Recovery**: Cycle 1 caps `Northbound` and `Southbound` at `60s` each (`120s` budget exhausted; `40` vehicles remain), and Cycle 2 reschedules and clears all remaining `40` vehicles.
6. **Deterministic Tie-Breaking End-to-End**: Equal-priority roads resolve by `maxWaitSeconds` then `roadId` across scheduler and signal execution.
7. **Zero-Traffic Scenario**: Produces `0` phases, keeps all signals `RED`, resets cycle state, and reports `0.00 s` average wait and `0 s` max wait.

```bash
g++ -std=c++17 -Wall -Wextra -Werror -Iinclude tests/test_system_integration.cpp src/traffic_data.cpp src/greedy_algorithm.cpp src/traffic_light.cpp src/waiting_time.cpp -o test_system_integration
./test_system_integration
```
**Result**: `All system integration tests passed!`

---

## 3. Integrated CLI Application Scenarios (`src/main.cpp`)

Build command:
```bash
g++ -std=c++17 -Wall -Wextra -Werror -Iinclude src/main.cpp src/traffic_data.cpp src/greedy_algorithm.cpp src/traffic_light.cpp src/waiting_time.cpp -o traffic_system
```

| Scenario | Input | Priority Order | Cycle Timing | Post-Cycle Remaining | Fixed-Time Avg / Max | Greedy Avg / Max | Verdict |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **1. Default 4-Way** | Mode `2` (`19` vehicles, `1` emergency on Road #3) | `#3 -> #4 -> #1 -> #2` | `43s` green, `9s` yellow, `52s` cycle | `0` vehicles | `61.64 s` / `112 s` | `25.11 s` / `48 s` | **59.26% faster** (Greedy reduces wait) |
| **2. Sample Input** | `tests/sample_input.txt` (`26` vehicles, `3` emergency) | `#4 -> #1 -> #2 -> #3` | `55s` green, `9s` yellow, `64s` cycle | `0` vehicles | `60.32 s` / `118 s` | `29.17 s` / `61 s` | **51.65% faster** (Greedy reduces wait) |
| **3. Peak Overload** | Mode `1` (`40, 35, 15, 10` vehicles at `0.50/s`) | `#1 -> #2` (`#3, #4` wait) | `120s` green, `3s` yellow, `123s` cycle | `40` vehicles (`10, 5, 15, 10`) | `53.15 s` / `119 s` | `80.40 s` / `123 s` | **51.27% slower** (Fixed-Time better under full budget saturation) |
| **4. Zero Traffic** | Mode `1` (`2` roads, `0` vehicles) | None (`0` phases) | `0s` green, `0s` yellow, `0s` cycle | `0` vehicles | `0.00 s` / `0 s` | `0.00 s` / `0 s` | Equal (`0.00 s` wait) |
