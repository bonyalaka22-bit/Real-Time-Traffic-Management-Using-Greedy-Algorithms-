# Planned Test Cases (Design Checklist)

Verification targets for team members implementing the `src/` modules against the `include/` contracts:

1. **Intersection & Data Validation (`TrafficDataManager`)**:
   - Verify `Road::queuedCount()` and `Road::emergencyCount()` reflect `Road::vehicles`.
   - Verify `validateIntersection()` normalizes invalid `laneCount`, `arrivalRatePerMin`, and `saturationFlowPerSec`.
2. **Greedy Scheduling (`GreedyScheduler`)**:
   - Verify roads with `VehicleType::EMERGENCY` vehicles receive highest priority via `emergencyWeight`.
   - Verify `allocatedGreenSec` stays within `[minGreenSeconds, maxGreenSeconds]` and sums within `totalCycleSeconds`.
3. **Signal Execution (`TrafficLightController`)**:
   - Verify sequential `GREEN -> YELLOW -> RED` state transitions and FIFO dequeueing from `Road::vehicles`.
4. **Waiting Time Analysis (`WaitingTimeAnalyzer`)**:
   - Verify Fixed-Time vs. Greedy average waiting-time comparison and zero-vehicle edge-case handling.
