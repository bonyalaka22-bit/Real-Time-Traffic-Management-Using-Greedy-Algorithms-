#include "greedy_algorithm.h"
#include "traffic_data.h"
#include "waiting_time.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

traffic::Road makeRoad(int id,
                       const std::string& name,
                       int queued,
                       int emergency,
                       double arrivalRate,
                       double saturationFlow) {
    traffic::Road road;
    road.roadId = id;
    road.name = name;
    road.arrivalRatePerMin = arrivalRate;
    road.saturationFlowPerSec = saturationFlow;
    for (int i = 0; i < queued; ++i) {
        traffic::Vehicle vehicle;
        vehicle.id = i + 1;
        vehicle.type = (i < emergency) ? traffic::VehicleType::EMERGENCY
                                       : traffic::VehicleType::CAR;
        road.vehicles.push_back(vehicle);
    }
    return road;
}

void testEmptyIntersectionAndEmptyQueues() {
    const traffic::Intersection emptyIntersection;
    const traffic::SchedulerConfig config;
    const traffic::SchedulePlan emptyPlan =
        traffic::GreedyScheduler::buildSchedule(emptyIntersection, config);

    const traffic::StrategyComparison emptyReport =
        traffic::WaitingTimeAnalyzer::compare(emptyIntersection, emptyPlan, config);
    assert(emptyReport.fixedTime.totalVehicles == 0);
    assert(emptyReport.fixedTime.totalWaitSeconds == 0.0);
    assert(emptyReport.fixedTime.averageWaitSeconds == 0.0);
    assert(emptyReport.fixedTime.maxWaitSeconds == 0);
    assert(emptyReport.greedy.totalVehicles == 0);
    assert(emptyReport.greedy.totalWaitSeconds == 0.0);
    assert(emptyReport.greedy.averageWaitSeconds == 0.0);
    assert(emptyReport.greedy.maxWaitSeconds == 0);
    assert(emptyReport.improvementPercent == 0.0);

    traffic::Intersection idleIntersection;
    idleIntersection.roads = {
        makeRoad(1, "North", 0, 0, 4.0, 0.5),
        makeRoad(2, "South", 0, 0, 3.0, 0.5)
    };
    const traffic::SchedulePlan idlePlan =
        traffic::GreedyScheduler::buildSchedule(idleIntersection, config);
    const traffic::StrategyComparison idleReport =
        traffic::WaitingTimeAnalyzer::compare(idleIntersection, idlePlan, config);
    assert(idleReport.fixedTime.totalVehicles == 0);
    assert(idleReport.fixedTime.maxWaitSeconds == 0);
    assert(idleReport.greedy.totalVehicles == 0);
    assert(idleReport.greedy.maxWaitSeconds == 0);
}

void testSingleVehicleMaxWaitConsistency() {
    traffic::Intersection intersection;
    intersection.roads = {
        makeRoad(1, "North", 1, 0, 0.0, 0.5)
    };
    const traffic::SchedulerConfig config;
    const traffic::SchedulePlan plan =
        traffic::GreedyScheduler::buildSchedule(intersection, config);
    const traffic::StrategyComparison report =
        traffic::WaitingTimeAnalyzer::compare(intersection, plan, config);

    // 1 vehicle at 0.5 veh/s departs at t = 2.0s under both strategies.
    assert(report.fixedTime.totalVehicles == 1);
    assert(std::abs(report.fixedTime.totalWaitSeconds - 2.0) < 1e-9);
    assert(std::abs(report.fixedTime.averageWaitSeconds - 2.0) < 1e-9);
    assert(report.fixedTime.maxWaitSeconds == 2);

    assert(report.greedy.totalVehicles == 1);
    assert(std::abs(report.greedy.totalWaitSeconds - 2.0) < 1e-9);
    assert(std::abs(report.greedy.averageWaitSeconds - 2.0) < 1e-9);
    assert(report.greedy.maxWaitSeconds == 2);
}

void testPartialClearanceAndUnscheduledRoads() {
    traffic::Intersection intersection;
    intersection.roads = {
        makeRoad(1, "Heavy Road A", 50, 0, 0.0, 0.5),
        makeRoad(2, "Heavy Road B", 50, 0, 0.0, 0.5),
        makeRoad(3, "Heavy Road C", 50, 0, 0.0, 0.5),
        makeRoad(4, "Heavy Road D", 50, 0, 0.0, 0.5)
    };

    const traffic::SchedulerConfig config; // totalCycle=120, maxGreen=60, yellow=3
    const traffic::SchedulePlan plan =
        traffic::GreedyScheduler::buildSchedule(intersection, config);
    assert(plan.phases.size() == 2);

    const traffic::StrategyComparison report =
        traffic::WaitingTimeAnalyzer::compare(intersection, plan, config);
    assert(report.fixedTime.totalVehicles == 200);
    assert(report.greedy.totalVehicles == 200);
    // Unscheduled roads C and D wait the entire 123s (60 + 3 + 60) cycle.
    assert(report.greedy.maxWaitSeconds == 123);
    // Fixed-time serves all 4 roads equally (30s green each -> max wait = 99 + 30 = 129s).
    assert(report.fixedTime.maxWaitSeconds == 129);
    // Under uniform overload, fixed-time averages lower wait than starving 2 roads.
    assert(report.improvementPercent < 0.0);
}

void testDuplicateRoadIdsDisambiguatedByName() {
    traffic::Intersection intersection;
    intersection.roads = {
        makeRoad(5, "Zulu", 2, 0, 0.0, 1.0),
        makeRoad(5, "Alpha", 4, 0, 0.0, 1.0)
    };

    const traffic::SchedulerConfig config;
    const traffic::SchedulePlan plan =
        traffic::GreedyScheduler::buildSchedule(intersection, config);
    assert(plan.phases.size() == 2);
    assert(plan.phases[0].roadName == "Alpha");
    assert(plan.phases[1].roadName == "Zulu");

    const traffic::WaitingStats greedy =
        traffic::WaitingTimeAnalyzer::evaluateGreedy(intersection, plan, config);
    assert(greedy.totalVehicles == 6);
    // Alpha (4 veh at 1.0/s, t=0): 1+2+3+4 = 10s.
    // Zulu (2 veh at 1.0/s, t=10+3=13s): 14+15 = 29s. Total = 39s.
    assert(std::abs(greedy.totalWaitSeconds - 39.0) < 1e-9);
    assert(greedy.maxWaitSeconds == 15);
}

void testInvalidInputsThrow() {
    traffic::Intersection intersection;
    intersection.roads.push_back(makeRoad(1, "North", 2, 0, 0.0, 0.5));

    traffic::SchedulerConfig badConfig;
    badConfig.minGreenSeconds = 0;
    bool threw = false;
    try {
        traffic::WaitingTimeAnalyzer::evaluateFixedTime(intersection, badConfig);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);

    traffic::Intersection badRoadIntersection;
    badRoadIntersection.roads.push_back(makeRoad(1, "Broken", 2, 0, 0.0, 0.0));
    threw = false;
    try {
        traffic::WaitingTimeAnalyzer::evaluateGreedy(
            badRoadIntersection, traffic::SchedulePlan{}, traffic::SchedulerConfig{});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);
}

void testReportFormattingAndStreamState() {
    const traffic::Intersection intersection =
        traffic::TrafficDataManager::createDefaultIntersection();
    const traffic::SchedulerConfig config;
    const traffic::SchedulePlan plan =
        traffic::GreedyScheduler::buildSchedule(intersection, config);
    const traffic::StrategyComparison report =
        traffic::WaitingTimeAnalyzer::compare(intersection, plan, config);

    const std::ios::fmtflags savedFlags = std::cout.flags();
    const std::streamsize savedPrecision = std::cout.precision();
    std::ostringstream output;
    std::streambuf* oldBuf = std::cout.rdbuf(output.rdbuf());
    traffic::WaitingTimeAnalyzer::printReport(report);
    std::cout.rdbuf(oldBuf);

    assert(std::cout.flags() == savedFlags);
    assert(std::cout.precision() == savedPrecision);

    const std::string text = output.str();
    assert(text.find("TRAFFIC STATISTICS REPORT") != std::string::npos);
    assert(text.find("Fixed-Time (Round-Robin) Strategy") != std::string::npos);
    assert(text.find("Greedy (Priority-Based) Strategy") != std::string::npos);
    assert(text.find("Greedy strategy REDUCES average waiting time.") != std::string::npos);
}

} // namespace

int main() {
    testEmptyIntersectionAndEmptyQueues();
    testSingleVehicleMaxWaitConsistency();
    testPartialClearanceAndUnscheduledRoads();
    testDuplicateRoadIdsDisambiguatedByName();
    testInvalidInputsThrow();
    testReportFormattingAndStreamState();

    std::cout << "All WaitingTimeAnalyzer unit tests passed!\n";
    return 0;
}
