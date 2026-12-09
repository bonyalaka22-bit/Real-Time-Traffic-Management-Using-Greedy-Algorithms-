# Bug-Fixing Report (Issue #6: System Integration & Testing)

## Summary

During the integration and system testing of all C++17 modules (`TrafficDataManager`, `GreedyScheduler`, `TrafficLightController`, `WaitingTimeAnalyzer`, and `main.cpp`), **1 compilation error** and **4 logical/integration bugs** were identified, fixed, and verified across unit and end-to-end system tests.

---

## Bugs Identified & Fixed

### 1. Compilation Error in `TrafficLightController` Unit Test (`tests/test_traffic_light.cpp`)
- **Symptom**: Compiling `tests/test_traffic_light.cpp` with `g++ -std=c++17 -Wall -Wextra -Werror` failed with:
  ```text
  error: cannot bind non-const lvalue reference of type 'traffic::Intersection&' to an rvalue of type 'traffic::Intersection'
  ```
- **Root Cause**: `testRejectsNegativeYellowDuration()` passed a temporary rvalue `traffic::Intersection{}` to `TrafficLightController::executeCycle(Intersection&, const SchedulePlan&, int)`.
- **Fix**: Replaced the temporary with a local lvalue `traffic::Intersection intersection;` in [test_traffic_light.cpp](../tests/test_traffic_light.cpp).
- **Verification**: `test_traffic_light.cpp` now compiles with zero warnings under `-Wall -Wextra -Werror` and passes all 3 test cases.

---

### 2. Non-Zero `maxWaitSeconds` Reported for Empty / Zero-Vehicle Intersections (`src/waiting_time.cpp`)
- **Symptom**: When `GreedyScheduler::buildSchedule()` returned an empty `SchedulePlan` because an intersection had `0` roads or `0` queued vehicles, `WaitingTimeAnalyzer::evaluateGreedy()` reported `maxWaitSeconds = 120 s` (`config.totalCycleSeconds`), whereas `evaluateFixedTime()` reported `0 s`.
- **Root Cause**: In `WaitingTimeAnalyzer::evaluateGreedy()`, the `if (plan.phases.empty())` branch unconditionally assigned `stats.maxWaitSeconds = config.totalCycleSeconds` without checking whether `stats.totalVehicles > 0`.
- **Fix**: Guarded `maxWaitSeconds` so it is `0` when `stats.totalVehicles == 0` in [waiting_time.cpp](../src/waiting_time.cpp).
- **Verification**: Verified in `test_waiting_time.cpp` (`testEmptyIntersectionAndEmptyQueues`), `test_system_integration.cpp` (`testZeroTrafficScenario`), and CLI Scenario 4 (`Empty Nighttime Junction`).

---

### 3. Overestimated `maxWaitSeconds` for Fully Cleared Roads (`src/waiting_time.cpp`)
- **Symptom**: For intersections where all queued vehicles on a road cleared before the allocated green window ended (e.g., 1 vehicle at `0.50 veh/s` departing at `2.0 s` inside a `30 s` Fixed-Time green slot), `WaitingTimeAnalyzer` reported `maxWaitSeconds = 30 s` even though `totalWaitSeconds` was `2.00 s`. On `tests/sample_input.txt`, Fixed-Time reported `129 s` instead of `118 s` and Greedy reported `64 s` instead of `61 s`.
- **Root Cause**: Both `evaluateFixedTime()` and `evaluateGreedy()` calculated `lastVehicleWait` using `timeBeforeGreen + greenSeconds` regardless of whether `cleared == road.queuedCount()`.
- **Fix**: Added `computeRoadMaxWait()` in [waiting_time.cpp](../src/waiting_time.cpp). When all queued vehicles clear (`cleared >= road.queuedCount()`), the last vehicle's wait is computed from its actual departure time `timeBeforeGreen + min(greenSeconds, cleared / saturationFlowPerSec)`; only roads with uncleared vehicles (`cleared < road.queuedCount()`) accrue `timeBeforeGreen + greenSeconds`.
- **Verification**: Verified in `test_waiting_time.cpp` (`testSingleVehicleMaxWaitConsistency`), `test_system_integration.cpp` (`testManualCliInputIntegration`), and CLI Scenarios 1 & 2.

---

### 4. Duplicate `roadId` Mismatch & Missing Config Validation in `WaitingTimeAnalyzer` (`src/waiting_time.cpp`)
- **Symptom**:
  1. `evaluateGreedy()` matched phases only by `road.roadId`, so intersections with duplicate `roadId`s (supported by `GreedyScheduler`'s name tie-breaker) matched the first road repeatedly and falsely marked other roads as scheduled.
  2. If a phase referenced an unknown road on the final phase, `accumulatedTime` erroneously added `yellowSeconds`.
  3. Invalid `SchedulerConfig` timing values or non-positive `saturationFlowPerSec` were not rejected consistently with `GreedyScheduler`.
- **Root Cause**: Linear ID-only scan without tracking matched road indices, missing last-phase check on the unmatched branch, and omitted parameter validation.
- **Fix**: Added `findUnscheduledRoadIndex()` (matching `(roadId, roadName)` first with `roadId` fallback when `roadName` is empty), tracked `std::vector<bool> scheduledRoads`, normalized `accumulatedTime` advancement, and added `validateConfig()` and `validateRoadFlow()` in [waiting_time.cpp](../src/waiting_time.cpp).
- **Verification**: Verified in `test_waiting_time.cpp` (`testDuplicateRoadIdsDisambiguatedByName`, `testInvalidInputsThrow`).

---

### 5. Post-Cycle Queue Visibility & Exception Safety in Driver (`src/main.cpp`)
- **Symptom**: After `TrafficLightController::executeCycle()` discharged vehicles, `main.cpp` exited after printing `WaitingTimeAnalyzer::printReport()` without showing the updated post-cycle queue state (making partial clearance in overloaded intersections invisible to CLI users) and did not catch exceptions at the top level.
- **Root Cause**: `TrafficDataManager::printIntersectionState(intersection)` was only invoked prior to scheduling.
- **Fix**: Added a `--- Post-Cycle Intersection Traffic Summary ---` print immediately after `executeCycle()` and wrapped `main()` in a `try / catch (const std::exception&)` block in [main.cpp](../src/main.cpp).
- **Verification**: Verified via end-to-end CLI runs across default, sample, heavy overload, and zero-traffic scenarios.

---

## Final Build & Verification Status

| Target | Build Command (`-std=c++17 -Wall -Wextra -Werror`) | Result |
| :--- | :--- | :--- |
| `traffic_system` | `g++ -std=c++17 -Wall -Wextra -Werror -Iinclude src/main.cpp src/traffic_data.cpp src/greedy_algorithm.cpp src/traffic_light.cpp src/waiting_time.cpp -o traffic_system` | Compiles cleanly, 4 CLI scenarios verified |
| `test_traffic_data` | `g++ -std=c++17 -Wall -Wextra -Werror -Iinclude tests/test_traffic_data.cpp src/traffic_data.cpp -o test_traffic_data` | Compiles cleanly, all 7 tests pass |
| `test_greedy_scheduler` | `g++ -std=c++17 -Wall -Wextra -Werror -Iinclude tests/test_greedy_scheduler.cpp src/greedy_algorithm.cpp src/traffic_data.cpp -o test_greedy_scheduler` | Compiles cleanly, all 12 tests pass |
| `test_traffic_light` | `g++ -std=c++17 -Wall -Wextra -Werror -Iinclude tests/test_traffic_light.cpp src/traffic_light.cpp src/traffic_data.cpp -o test_traffic_light` | Compiles cleanly, all 3 tests pass |
| `test_waiting_time` | `g++ -std=c++17 -Wall -Wextra -Werror -Iinclude tests/test_waiting_time.cpp src/waiting_time.cpp src/greedy_algorithm.cpp src/traffic_data.cpp -o test_waiting_time` | Compiles cleanly, all 6 tests pass |
| `test_system_integration` | `g++ -std=c++17 -Wall -Wextra -Werror -Iinclude tests/test_system_integration.cpp src/traffic_data.cpp src/greedy_algorithm.cpp src/traffic_light.cpp src/waiting_time.cpp -o test_system_integration` | Compiles cleanly, all 7 scenarios pass |
