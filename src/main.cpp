#include "greedy_algorithm.h"
#include "traffic_data.h"
#include "traffic_light.h"
#include "waiting_time.h"
#include <iostream>

int main() {
    std::cout << "=== Real-Time Traffic Management System (Architecture Skeleton) ===\n";

    // 1. Initialize Traffic Intersection Model (TrafficDataManager)
    traffic::Intersection intersection = traffic::TrafficDataManager::createDefaultIntersection();
    traffic::TrafficDataManager::validateIntersection(intersection);
    traffic::TrafficDataManager::printIntersectionState(intersection);

    // 2. Generate Greedy Signal Plan (GreedyScheduler)
    const traffic::SchedulerConfig config;
    const traffic::SchedulePlan plan = traffic::GreedyScheduler::buildSchedule(intersection, config);
    traffic::GreedyScheduler::printSchedulePlan(plan);

    // 3. Evaluate Waiting Time Comparison (WaitingTimeAnalyzer)
    const traffic::StrategyComparison report =
        traffic::WaitingTimeAnalyzer::compare(intersection, plan, config);

    // 4. Execute Signal Cycle (TrafficLightController)
    traffic::TrafficLightController::executeCycle(intersection, plan, config.yellowSeconds);
    traffic::WaitingTimeAnalyzer::printReport(report);

    return 0;
}
