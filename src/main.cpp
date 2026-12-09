#include "greedy_algorithm.h"
#include "traffic_data.h"
#include "traffic_light.h"
#include "waiting_time.h"
#include <algorithm>
#include <cctype>
#include <exception>
#include <iostream>
#include <string>

namespace {

int promptInputMode() {
    std::cout << "Select traffic data input mode:\n"
              << "  1. Enter traffic data manually\n"
              << "  2. Load default sample intersection\n";

    while (true) {
        std::cout << "Enter choice (1 or 2): ";
        std::string line;
        if (!std::getline(std::cin, line)) {
            std::cout << "\n[Notice] Input stream closed; loading default sample intersection.\n";
            return 2;
        }

        const auto first = std::find_if_not(line.begin(), line.end(), [](unsigned char ch) {
            return std::isspace(ch) != 0;
        });
        const auto last = std::find_if_not(line.rbegin(), line.rend(), [](unsigned char ch) {
            return std::isspace(ch) != 0;
        }).base();
        const std::string trimmed = (first < last) ? std::string(first, last) : std::string();

        if (trimmed == "1") {
            return 1;
        }
        if (trimmed == "2") {
            return 2;
        }
        std::cout << "  [Invalid choice] Please enter 1 or 2.\n";
    }
}

} // namespace

int main() {
    try {
        std::cout << "=== Real-Time Traffic Management System ===\n";

        // 1. Initialize Traffic Intersection Model (TrafficDataManager)
        const int mode = promptInputMode();
        traffic::Intersection intersection =
            (mode == 1) ? traffic::TrafficDataManager::loadFromInput()
                        : traffic::TrafficDataManager::createDefaultIntersection();
        traffic::TrafficDataManager::validateIntersection(intersection);
        std::cout << "\n--- Current Intersection Traffic Summary ---\n";
        traffic::TrafficDataManager::printIntersectionState(intersection);
        std::cout << "\n";

        // 2. Generate Greedy Signal Plan (GreedyScheduler)
        const traffic::SchedulerConfig config;
        const traffic::SchedulePlan plan = traffic::GreedyScheduler::buildSchedule(intersection, config);
        traffic::GreedyScheduler::printSchedulePlan(plan);

        // 3. Evaluate Waiting Time Comparison (WaitingTimeAnalyzer)
        const traffic::StrategyComparison report =
            traffic::WaitingTimeAnalyzer::compare(intersection, plan, config);

        // 4. Execute Signal Cycle (TrafficLightController)
        traffic::TrafficLightController::executeCycle(intersection, plan, config.yellowSeconds);
        std::cout << "\n--- Post-Cycle Intersection Traffic Summary ---\n";
        traffic::TrafficDataManager::printIntersectionState(intersection);

        traffic::WaitingTimeAnalyzer::printReport(report);
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "[Error] " << ex.what() << "\n";
        return 1;
    }
}
