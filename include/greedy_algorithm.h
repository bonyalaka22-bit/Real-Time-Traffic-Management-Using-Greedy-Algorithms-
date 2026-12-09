#ifndef GREEDY_ALGORITHM_H
#define GREEDY_ALGORITHM_H

#include "traffic_data.h"
#include <string>
#include <vector>

namespace traffic {

/**
 * @brief Timing and weighting configuration for greedy signal scheduling.
 */
struct SchedulerConfig {
    int totalCycleSeconds = 120;   ///< Total green budget distributed across one cycle
    int minGreenSeconds = 10;      ///< Minimum green duration per active road
    int maxGreenSeconds = 60;      ///< Maximum green duration per road per cycle
    int yellowSeconds = 3;         ///< Yellow clearance transition duration
    double emergencyWeight = 1000.0; ///< Priority boost applied per emergency vehicle
};

/**
 * @brief Single scheduled green phase produced by the greedy algorithm for a road.
 */
struct SignalPhasePlan {
    int roadId = 0;
    std::string roadName;
    double priorityScore = 0.0;
    int allocatedGreenSec = 0;
    int expectedCleared = 0;
    bool hasEmergency = false;
};

/**
 * @brief Complete ordered green-phase schedule passed to TrafficLightController
 *        and WaitingTimeAnalyzer.
 */
struct SchedulePlan {
    std::vector<SignalPhasePlan> phases;
    int totalGreenSec = 0;
    int totalYellowSec = 0;
    int totalCycleSec = 0;
};

/**
 * @brief Greedy scheduling component.
 *
 * Interaction Contract:
 *  - Consumes `Intersection` state from `TrafficDataManager`.
 *  - Produces an ordered `SchedulePlan` based on road priority scores.
 *  - Passes `SchedulePlan` to `TrafficLightController` (execution) and
 *    `WaitingTimeAnalyzer` (performance evaluation).
 */
class GreedyScheduler {
public:
    /**
     * @brief Scores current and near-term demand, adjusted for discharge capacity
     *        and boosted per emergency vehicle.
     *
     * The score is (queued vehicles + expected arrivals in one minute) /
     * saturation flow per second + emergencyWeight * emergency vehicle count.
     * Invalid traffic values or an invalid emergency weight throw an exception.
     */
    static double computeRoadPriority(const Road& road, const SchedulerConfig& config);

    /**
     * @brief Generates a priority-queue-ordered SchedulePlan for the intersection.
     *
     * Equal scores are resolved by longest wait, then ascending road ID, road
     * name, and original input order. Roads without queued vehicles are omitted.
     */
    static SchedulePlan buildSchedule(const Intersection& intersection,
                                      const SchedulerConfig& config = SchedulerConfig{});

    /**
     * @brief Prints the generated greedy schedule table.
     */
    static void printSchedulePlan(const SchedulePlan& plan);
};

} // namespace traffic

#endif // GREEDY_ALGORITHM_H
