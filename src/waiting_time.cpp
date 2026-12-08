#include "waiting_time.h"
#include <iostream>

namespace traffic {

WaitingStats WaitingTimeAnalyzer::evaluateFixedTime(const Intersection& intersection,
                                                    const SchedulerConfig& config) {
    // TODO: Compute baseline round-robin fixed-time waiting statistics.
    (void)intersection;
    (void)config;
    return WaitingStats{};
}

WaitingStats WaitingTimeAnalyzer::evaluateGreedy(const Intersection& intersection,
                                                 const SchedulePlan& plan,
                                                 const SchedulerConfig& config) {
    // TODO: Compute waiting statistics for the greedy SchedulePlan.
    (void)intersection;
    (void)plan;
    (void)config;
    return WaitingStats{};
}

StrategyComparison WaitingTimeAnalyzer::compare(const Intersection& intersection,
                                                const SchedulePlan& plan,
                                                const SchedulerConfig& config) {
    // TODO: Evaluate both strategies and calculate percentage improvement.
    StrategyComparison result;
    result.fixedTime = evaluateFixedTime(intersection, config);
    result.greedy = evaluateGreedy(intersection, plan, config);
    return result;
}

void WaitingTimeAnalyzer::printReport(const StrategyComparison& report) {
    std::cout << "[WaitingTimeAnalyzer] Avg Wait (Fixed vs Greedy): "
              << report.fixedTime.averageWaitSeconds << "s vs "
              << report.greedy.averageWaitSeconds << "s\n";
}

} // namespace traffic
