#ifndef WAITING_TIME_H
#define WAITING_TIME_H

#include "greedy_algorithm.h"
#include "traffic_data.h"

namespace traffic {

/**
 * @brief Aggregated vehicle waiting metrics for a single scheduling strategy.
 */
struct WaitingStats {
    int totalVehicles = 0;
    double totalWaitSeconds = 0.0;
    double averageWaitSeconds = 0.0;
    int maxWaitSeconds = 0;
};

/**
 * @brief Comparison output contrasting Fixed-Time vs. Greedy scheduling.
 */
struct StrategyComparison {
    WaitingStats fixedTime;
    WaitingStats greedy;
    double improvementPercent = 0.0;
};

/**
 * @brief Performance evaluation component.
 *
 * Interaction Contract:
 *  - Reads the initial `Intersection` snapshot and `GreedyScheduler`'s `SchedulePlan`.
 *  - Computes baseline Fixed-Time waiting statistics vs. Greedy waiting statistics.
 */
class WaitingTimeAnalyzer {
public:
    static WaitingStats evaluateFixedTime(const Intersection& intersection,
                                          const SchedulerConfig& config = SchedulerConfig{});

    static WaitingStats evaluateGreedy(const Intersection& intersection,
                                       const SchedulePlan& plan,
                                       const SchedulerConfig& config = SchedulerConfig{});

    static StrategyComparison compare(const Intersection& intersection,
                                      const SchedulePlan& plan,
                                      const SchedulerConfig& config = SchedulerConfig{});

    static void printReport(const StrategyComparison& report);
};

} // namespace traffic

#endif // WAITING_TIME_H
