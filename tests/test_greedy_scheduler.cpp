#include "greedy_algorithm.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

traffic::Road makeRoad(int id,
                       const std::string& name,
                       int queued,
                       int emergency,
                       int waitSeconds,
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
        vehicle.type = i < emergency ? traffic::VehicleType::EMERGENCY
                                     : traffic::VehicleType::CAR;
        vehicle.waitTimeSec = waitSeconds;
        road.vehicles.push_back(vehicle);
    }
    return road;
}

void testPriorityFormula() {
    const traffic::Road road = makeRoad(1, "Main Road", 6, 1, 25, 12.0, 0.5);
    const double priority = traffic::GreedyScheduler::computeRoadPriority(
        road, traffic::SchedulerConfig{});
    assert(std::abs(priority - 1036.0) < 1e-9);

    const traffic::Road higherDensity = makeRoad(2, "Busy Road", 10, 0, 5, 0.0, 0.5);
    const traffic::Road lowerDensity = makeRoad(3, "Quiet Road", 5, 0, 5, 0.0, 0.5);
    assert(traffic::GreedyScheduler::computeRoadPriority(
               higherDensity, traffic::SchedulerConfig{})
           > traffic::GreedyScheduler::computeRoadPriority(
               lowerDensity, traffic::SchedulerConfig{}));
}

void testArrivalRateAndSaturationFlowAffectPriority() {
    const traffic::Road baseline = makeRoad(1, "Baseline", 4, 0, 0, 6.0, 0.5);
    const traffic::Road higherArrival = makeRoad(2, "Higher Arrival", 4, 0, 0, 12.0, 0.5);
    const traffic::Road higherCapacity = makeRoad(3, "Higher Capacity", 4, 0, 0, 6.0, 1.0);
    const traffic::SchedulerConfig config;

    const double baselinePriority =
        traffic::GreedyScheduler::computeRoadPriority(baseline, config);
    assert(std::abs(baselinePriority - 20.0) < 1e-9);
    assert(traffic::GreedyScheduler::computeRoadPriority(higherArrival, config)
           > baselinePriority);
    assert(traffic::GreedyScheduler::computeRoadPriority(higherCapacity, config)
           < baselinePriority);
}

void testGreedyOrderingAndQueueFields() {
    traffic::Intersection intersection;
    intersection.roads = {
        makeRoad(1, "Regular Road", 8, 0, 30, 0.0, 1.0),
        makeRoad(2, "Emergency Road", 1, 1, 5, 0.0, 1.0),
        makeRoad(3, "Empty Road", 0, 0, 0, 0.0, 1.0)
    };

    const traffic::SchedulePlan plan =
        traffic::GreedyScheduler::buildSchedule(intersection);
    assert(plan.phases.size() == 2);
    assert(plan.phases[0].roadId == 2);
    assert(plan.phases[0].hasEmergency);
    assert(plan.phases[1].roadId == 1);
    assert(!plan.phases[1].hasEmergency);
    assert(plan.phases[0].expectedCleared == 1);
    assert(plan.totalGreenSec <= traffic::SchedulerConfig{}.totalCycleSeconds);
    assert(plan.totalCycleSec == plan.totalGreenSec + plan.totalYellowSec);
}

void testDeterministicTieBreaking() {
    traffic::Intersection intersection;
    intersection.roads = {
        makeRoad(1, "First by ID", 3, 0, 10, 0.0, 1.0),
        makeRoad(9, "Longest Wait", 3, 0, 40, 0.0, 1.0),
        makeRoad(3, "Second by ID", 3, 0, 40, 0.0, 1.0)
    };

    const traffic::SchedulePlan plan =
        traffic::GreedyScheduler::buildSchedule(intersection);
    assert(plan.phases.size() == 3);
    assert(plan.phases[0].roadId == 3);
    assert(plan.phases[1].roadId == 9);
    assert(plan.phases[2].roadId == 1);

    const traffic::SchedulePlan repeated =
        traffic::GreedyScheduler::buildSchedule(intersection);
    for (std::size_t i = 0; i < plan.phases.size(); ++i) {
        assert(plan.phases[i].roadId == repeated.phases[i].roadId);
    }
}

void testDuplicateRoadIdsUseNameFallback() {
    traffic::Intersection intersection;
    intersection.roads = {
        makeRoad(5, "Zulu", 2, 0, 15, 0.0, 1.0),
        makeRoad(5, "Alpha", 2, 0, 15, 0.0, 1.0),
        makeRoad(5, "Beta", 2, 0, 15, 0.0, 1.0)
    };

    const traffic::SchedulePlan plan =
        traffic::GreedyScheduler::buildSchedule(intersection);
    assert(plan.phases.size() == 3);
    assert(plan.phases[0].roadName == "Alpha");
    assert(plan.phases[1].roadName == "Beta");
    assert(plan.phases[2].roadName == "Zulu");
}

void testSingleEmptyAndLimitedBudget() {
    traffic::Intersection intersection;
    intersection.roads.push_back(
        makeRoad(7, "Only Road", 2, 0, 0, 0.0, 1.0));
    const traffic::SchedulePlan single =
        traffic::GreedyScheduler::buildSchedule(intersection);
    assert(single.phases.size() == 1);
    assert(single.phases[0].roadId == 7);
    assert(single.totalYellowSec == 0);

    const traffic::SchedulePlan empty =
        traffic::GreedyScheduler::buildSchedule(traffic::Intersection{});
    assert(empty.phases.empty());
    assert(empty.totalGreenSec == 0);

    intersection.roads.push_back(
        makeRoad(8, "Second Road", 1, 0, 0, 0.0, 1.0));
    traffic::SchedulerConfig shortCycle;
    shortCycle.totalCycleSeconds = 15;
    const traffic::SchedulePlan limited =
        traffic::GreedyScheduler::buildSchedule(intersection, shortCycle);
    assert(limited.phases.size() == 1);
    assert(limited.phases[0].roadId == 7);
    assert(limited.totalGreenSec == 10);
}

void testMinimumGreenBudgetBoundary() {
    traffic::Intersection intersection;
    intersection.roads.push_back(
        makeRoad(4, "Boundary Road", 1, 0, 0, 0.0, 1.0));

    traffic::SchedulerConfig config;
    config.totalCycleSeconds = config.minGreenSeconds - 1;
    const traffic::SchedulePlan tooShort =
        traffic::GreedyScheduler::buildSchedule(intersection, config);
    assert(tooShort.phases.empty());
    assert(tooShort.totalGreenSec == 0);

    config.totalCycleSeconds = config.minGreenSeconds;
    const traffic::SchedulePlan exactFit =
        traffic::GreedyScheduler::buildSchedule(intersection, config);
    assert(exactFit.phases.size() == 1);
    assert(exactFit.phases[0].allocatedGreenSec == config.minGreenSeconds);
}

void testGreenCapAndFractionalDischarge() {
    traffic::Intersection highDemand;
    highDemand.roads.push_back(
        makeRoad(1, "High Demand", 100, 0, 0, 0.0, 0.5));
    traffic::SchedulerConfig cappedConfig;
    cappedConfig.maxGreenSeconds = 30;
    const traffic::SchedulePlan capped =
        traffic::GreedyScheduler::buildSchedule(highDemand, cappedConfig);
    assert(capped.phases.size() == 1);
    assert(capped.phases[0].allocatedGreenSec == 30);
    assert(capped.phases[0].expectedCleared == 15);

    traffic::Intersection fractionalFlow;
    fractionalFlow.roads.push_back(
        makeRoad(2, "Fractional Flow", 3, 0, 0, 0.0, 0.45));
    const traffic::SchedulePlan fractional =
        traffic::GreedyScheduler::buildSchedule(fractionalFlow);
    assert(fractional.phases.size() == 1);
    assert(fractional.phases[0].allocatedGreenSec == 10);
    assert(fractional.phases[0].expectedCleared == 3);
}

void testYellowAccountingAndOverflow() {
    traffic::Intersection intersection;
    intersection.roads = {
        makeRoad(1, "First", 1, 0, 0, 0.0, 1.0),
        makeRoad(2, "Second", 1, 0, 0, 0.0, 1.0)
    };

    traffic::SchedulerConfig config;
    config.totalCycleSeconds = 20;
    const traffic::SchedulePlan plan =
        traffic::GreedyScheduler::buildSchedule(intersection, config);
    assert(plan.phases.size() == 2);
    assert(plan.totalGreenSec == 20);
    assert(plan.totalYellowSec == config.yellowSeconds);
    assert(plan.totalCycleSec == 20 + config.yellowSeconds);

    config.yellowSeconds = std::numeric_limits<int>::max();
    bool threw = false;
    try {
        traffic::GreedyScheduler::buildSchedule(intersection, config);
    } catch (const std::overflow_error&) {
        threw = true;
    }
    assert(threw);
}

void testInvalidTrafficAndConfiguration() {
    traffic::Road invalid = makeRoad(1, "Invalid Road", 1, 0, 0, 0.0, 0.0);
    bool threw = false;
    try {
        traffic::GreedyScheduler::computeRoadPriority(
            invalid, traffic::SchedulerConfig{});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);

    invalid.saturationFlowPerSec = 1.0;
    invalid.arrivalRatePerMin = std::numeric_limits<double>::quiet_NaN();
    threw = false;
    try {
        traffic::GreedyScheduler::computeRoadPriority(
            invalid, traffic::SchedulerConfig{});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);

    invalid.arrivalRatePerMin = 0.0;
    invalid.vehicles[0].waitTimeSec = -1;
    threw = false;
    try {
        traffic::GreedyScheduler::buildSchedule(
            traffic::Intersection{"Invalid", {invalid}, -1, 0});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);

    traffic::SchedulerConfig invalidConfig;
    invalidConfig.minGreenSeconds = 0;
    threw = false;
    try {
        traffic::GreedyScheduler::buildSchedule(
            traffic::Intersection{}, invalidConfig);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);
}

void testRejectsRemainingInvalidConfigurationValues() {
    traffic::Road negativeRate = makeRoad(1, "Negative Rate", 1, 0, 0, -1.0, 1.0);
    bool threw = false;
    try {
        traffic::GreedyScheduler::computeRoadPriority(
            negativeRate, traffic::SchedulerConfig{});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);

    const traffic::Road validRoad = makeRoad(2, "Valid", 1, 0, 0, 0.0, 1.0);
    traffic::SchedulerConfig invalidWeight;
    invalidWeight.emergencyWeight = std::numeric_limits<double>::quiet_NaN();
    threw = false;
    try {
        traffic::GreedyScheduler::computeRoadPriority(validRoad, invalidWeight);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);

    const auto rejectsTiming = [](const traffic::SchedulerConfig& config) {
        bool invalid = false;
        try {
            traffic::GreedyScheduler::buildSchedule(traffic::Intersection{}, config);
        } catch (const std::invalid_argument&) {
            invalid = true;
        }
        assert(invalid);
    };

    traffic::SchedulerConfig invalidMax;
    invalidMax.maxGreenSeconds = invalidMax.minGreenSeconds - 1;
    rejectsTiming(invalidMax);

    traffic::SchedulerConfig invalidYellow;
    invalidYellow.yellowSeconds = -1;
    rejectsTiming(invalidYellow);

    traffic::SchedulerConfig invalidCycle;
    invalidCycle.totalCycleSeconds = -1;
    rejectsTiming(invalidCycle);
}

void testScheduleReportAndStreamState() {
    traffic::SchedulePlan plan;
    traffic::SignalPhasePlan phase;
    phase.roadId = 4;
    phase.roadName = "Report Road";
    phase.priorityScore = 12.345;
    phase.allocatedGreenSec = 10;
    phase.expectedCleared = 5;
    phase.hasEmergency = true;
    plan.phases.push_back(phase);
    plan.totalGreenSec = 10;
    plan.totalYellowSec = 0;
    plan.totalCycleSec = 10;

    const std::ios::fmtflags originalFlags = std::cout.flags();
    const std::streamsize originalPrecision = std::cout.precision();
    std::ostringstream output;
    std::streambuf* originalBuffer = std::cout.rdbuf(output.rdbuf());
    traffic::GreedyScheduler::printSchedulePlan(plan);
    std::cout.rdbuf(originalBuffer);

    const std::string report = output.str();
    assert(report.find("Road #4 [Report Road]") != std::string::npos);
    assert(report.find("priority=12.35") != std::string::npos);
    assert(report.find("expected cleared=5") != std::string::npos);
    assert(report.find("emergency=yes") != std::string::npos);
    assert(report.find("Green: 10s, Yellow: 0s, Cycle: 10s") != std::string::npos);
    assert(std::cout.flags() == originalFlags);
    assert(std::cout.precision() == originalPrecision);
}

} // namespace

int main() {
    testPriorityFormula();
    testArrivalRateAndSaturationFlowAffectPriority();
    testGreedyOrderingAndQueueFields();
    testDeterministicTieBreaking();
    testDuplicateRoadIdsUseNameFallback();
    testSingleEmptyAndLimitedBudget();
    testMinimumGreenBudgetBoundary();
    testGreenCapAndFractionalDischarge();
    testYellowAccountingAndOverflow();
    testInvalidTrafficAndConfiguration();
    testRejectsRemainingInvalidConfigurationValues();
    testScheduleReportAndStreamState();
    std::cout << "All GreedyScheduler unit tests passed!\n";
    return 0;
}
