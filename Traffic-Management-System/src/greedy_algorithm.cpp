#include "greedy_algorithm.h"
#include <iostream>

namespace traffic {

double GreedyScheduler::computeRoadPriority(const Road& road, const SchedulerConfig& config) {
    // TODO: Implement greedy priority scoring formula using queued vehicles,
    // arrival rate, saturation flow, and emergencyWeight.
    (void)road;
    (void)config;
    return 0.0;
}

SchedulePlan GreedyScheduler::buildSchedule(const Intersection& intersection,
                                            const SchedulerConfig& config) {
    // TODO: Score active roads, sort descending by priority, and allocate
    // green durations within [minGreenSeconds, maxGreenSeconds].
    (void)intersection;
    (void)config;
    return SchedulePlan{};
}

void GreedyScheduler::printSchedulePlan(const SchedulePlan& plan) {
    std::cout << "[GreedyScheduler] Planned phases: " << plan.phases.size() << "\n";
    // TODO: Print ordered schedule details once buildSchedule is implemented.
}

} // namespace traffic
