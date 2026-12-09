#include "greedy_algorithm.h"
#include "traffic_data.h"
#include "traffic_light.h"
#include "waiting_time.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

class StreamRedirect {
public:
    StreamRedirect(std::istream& inStream, std::ostream& outStream)
        : oldCin_(std::cin.rdbuf(inStream.rdbuf())),
          oldCout_(std::cout.rdbuf(outStream.rdbuf())) {}

    ~StreamRedirect() {
        std::cin.rdbuf(oldCin_);
        std::cout.rdbuf(oldCout_);
    }

private:
    std::streambuf* oldCin_;
    std::streambuf* oldCout_;
};

void verifyMutualExclusionAndTransitions(const std::string& log,
                                         const std::vector<std::string>& expectedGreenOrder) {
    std::istringstream lines(log);
    std::string line;
    int activeGreenCount = 0;
    std::vector<std::string> observedGreenOrder;

    while (std::getline(lines, line)) {
        if (line.find("[TrafficLightController] Current signal status:") != std::string::npos) {
            activeGreenCount = 0;
        } else if (line.find(": GREEN") != std::string::npos) {
            ++activeGreenCount;
            assert(activeGreenCount <= 1);
            const std::size_t start = line.find('[');
            const std::size_t end = line.find(']');
            assert(start != std::string::npos && end != std::string::npos && end > start);
            observedGreenOrder.push_back(line.substr(start + 1, end - start - 1));
        }
    }

    assert(observedGreenOrder == expectedGreenOrder);
}

traffic::Road makeRoad(int id,
                       const std::string& name,
                       int lanes,
                       double arrivalRate,
                       double saturationFlow,
                       int queued,
                       int emergency,
                       int baseWaitSec) {
    traffic::Road road;
    road.roadId = id;
    road.name = name;
    road.laneCount = lanes;
    road.arrivalRatePerMin = arrivalRate;
    road.saturationFlowPerSec = saturationFlow;
    for (int i = 0; i < queued; ++i) {
        traffic::Vehicle v;
        v.id = id * 1000 + i + 1;
        v.type = (i < emergency) ? traffic::VehicleType::EMERGENCY : traffic::VehicleType::CAR;
        v.waitTimeSec = baseWaitSec - i;
        if (v.waitTimeSec < 0) {
            v.waitTimeSec = 0;
        }
        road.vehicles.push_back(v);
    }
    return road;
}

void testDefaultIntersectionPipeline() {
    traffic::Intersection intersection =
        traffic::TrafficDataManager::createDefaultIntersection();
    traffic::TrafficDataManager::validateIntersection(intersection);

    const traffic::SchedulerConfig config;
    const traffic::SchedulePlan plan =
        traffic::GreedyScheduler::buildSchedule(intersection, config);

    // Eastbound (Road #3) has 1 emergency vehicle, so it must be served first.
    // Remaining roads ordered by (queued + arrival) / satFlow:
    // Westbound #4 (40.0), Northbound #1 (34.0), Southbound #2 (22.0).
    assert(plan.phases.size() == 4);
    assert(plan.phases[0].roadId == 3);
    assert(plan.phases[0].hasEmergency);
    assert(plan.phases[1].roadId == 4);
    assert(plan.phases[2].roadId == 1);
    assert(plan.phases[3].roadId == 2);

    const traffic::StrategyComparison report =
        traffic::WaitingTimeAnalyzer::compare(intersection, plan, config);
    assert(report.fixedTime.totalVehicles == 19);
    assert(report.greedy.totalVehicles == 19);
    assert(report.greedy.averageWaitSeconds < report.fixedTime.averageWaitSeconds);
    assert(report.improvementPercent > 50.0);

    std::ostringstream log;
    std::streambuf* oldCout = std::cout.rdbuf(log.rdbuf());
    traffic::TrafficLightController::executeCycle(intersection, plan, config.yellowSeconds);
    std::cout.rdbuf(oldCout);

    verifyMutualExclusionAndTransitions(
        log.str(),
        {"Eastbound Road", "Westbound Road", "Northbound Road", "Southbound Road"});

    for (const auto& road : intersection.roads) {
        assert(road.queuedCount() == 0);
    }
    assert(intersection.activeRoadId == -1);
    assert(intersection.currentCycleTimeSec == 0);
}

void testManualCliInputIntegration() {
    const std::string manualInput =
        "Central 4-Way Intersection\n"
        "4\n"
        "1\nNorthbound Road\n2\n12.5\n0.50\n8\n1\n"
        "2\nSouthbound Road\n2\n8.0\n0.50\n5\n0\n"
        "3\nEastbound Road\n1\n6.5\n0.45\n3\n0\n"
        "4\nWestbound Road\n2\n15.0\n0.55\n10\n2\n";

    std::istringstream fakeIn(manualInput);
    std::ostringstream fakeOut;
    traffic::Intersection intersection;
    {
        StreamRedirect redirect(fakeIn, fakeOut);
        intersection = traffic::TrafficDataManager::loadFromInput();
    }
    traffic::TrafficDataManager::validateIntersection(intersection);

    const traffic::SchedulerConfig config;
    const traffic::SchedulePlan plan =
        traffic::GreedyScheduler::buildSchedule(intersection, config);
    assert(plan.phases.size() == 4);
    assert(plan.phases[0].roadId == 4); // 2 emergency vehicles
    assert(plan.phases[1].roadId == 1); // 1 emergency vehicle
    assert(plan.phases[2].roadId == 2); // priority 26.00
    assert(plan.phases[3].roadId == 3); // priority 21.11
    assert(plan.totalGreenSec == 55);
    assert(plan.totalYellowSec == 9);
    assert(plan.totalCycleSec == 64);

    const traffic::StrategyComparison report =
        traffic::WaitingTimeAnalyzer::compare(intersection, plan, config);
    assert(report.greedy.totalVehicles == 26);
    assert(report.greedy.maxWaitSeconds == 61);
    assert(report.fixedTime.maxWaitSeconds == 118);
    assert(report.improvementPercent > 50.0);

    std::ostringstream lightLog;
    std::streambuf* oldCout = std::cout.rdbuf(lightLog.rdbuf());
    traffic::TrafficLightController::executeCycle(intersection, plan, config.yellowSeconds);
    std::cout.rdbuf(oldCout);

    verifyMutualExclusionAndTransitions(
        lightLog.str(),
        {"Westbound Road", "Northbound Road", "Southbound Road", "Eastbound Road"});

    for (const auto& road : intersection.roads) {
        assert(road.queuedCount() == 0);
    }
}

void testAsymmetricEmptyApproachesScenario() {
    traffic::Intersection intersection;
    intersection.intersectionName = "Asymmetric Junction";
    intersection.roads = {
        makeRoad(1, "Empty North", 2, 0.0, 0.50, 0, 0, 0),
        makeRoad(2, "Empty South", 2, 0.0, 0.50, 0, 0, 0),
        makeRoad(3, "Light East",  1, 2.0, 0.50, 2, 0, 10),
        makeRoad(4, "Heavy West",  2, 20.0, 0.50, 12, 0, 30)
    };
    traffic::TrafficDataManager::validateIntersection(intersection);

    const traffic::SchedulerConfig config;
    const traffic::SchedulePlan plan =
        traffic::GreedyScheduler::buildSchedule(intersection, config);

    // Empty roads omitted; Heavy West served first before Light East.
    assert(plan.phases.size() == 2);
    assert(plan.phases[0].roadId == 4);
    assert(plan.phases[0].allocatedGreenSec == 24);
    assert(plan.phases[1].roadId == 3);
    assert(plan.phases[1].allocatedGreenSec == 10);

    const traffic::StrategyComparison report =
        traffic::WaitingTimeAnalyzer::compare(intersection, plan, config);
    assert(report.greedy.averageWaitSeconds < report.fixedTime.averageWaitSeconds);
    assert(report.improvementPercent > 75.0);

    std::ostringstream log;
    std::streambuf* oldCout = std::cout.rdbuf(log.rdbuf());
    traffic::TrafficLightController::executeCycle(intersection, plan, config.yellowSeconds);
    std::cout.rdbuf(oldCout);

    verifyMutualExclusionAndTransitions(log.str(), {"Heavy West", "Light East"});
    for (const auto& road : intersection.roads) {
        assert(road.queuedCount() == 0);
    }
}

void testEmergencyPreemptionOverHeavyBacklog() {
    traffic::Intersection intersection;
    intersection.intersectionName = "Hospital Corridor";
    intersection.roads = {
        makeRoad(1, "Commuter Artery", 3, 25.0, 1.0, 25, 0, 45),
        makeRoad(2, "Ambulance Lane",  1, 2.0,  0.5, 1,  1, 5)
    };
    traffic::TrafficDataManager::validateIntersection(intersection);

    const traffic::SchedulerConfig config;
    const traffic::SchedulePlan plan =
        traffic::GreedyScheduler::buildSchedule(intersection, config);
    assert(plan.phases.size() == 2);
    assert(plan.phases[0].roadId == 2);
    assert(plan.phases[0].hasEmergency);
    assert(plan.phases[1].roadId == 1);

    std::ostringstream log;
    std::streambuf* oldCout = std::cout.rdbuf(log.rdbuf());
    traffic::TrafficLightController::executeCycle(intersection, plan, config.yellowSeconds);
    std::cout.rdbuf(oldCout);

    verifyMutualExclusionAndTransitions(log.str(), {"Ambulance Lane", "Commuter Artery"});
    assert(intersection.roads[0].queuedCount() == 0);
    assert(intersection.roads[1].queuedCount() == 0);
}

void testHeavyCongestionAndMultiCycleRecovery() {
    traffic::Intersection intersection;
    intersection.intersectionName = "Peak Rush-Hour Hub";
    intersection.roads = {
        makeRoad(1, "Northbound", 2, 18.0, 0.50, 40, 0, 60),
        makeRoad(2, "Southbound", 2, 16.0, 0.50, 35, 0, 50),
        makeRoad(3, "Eastbound",  2, 10.0, 0.50, 15, 0, 40),
        makeRoad(4, "Westbound",  2,  8.0, 0.50, 10, 0, 30)
    };
    traffic::TrafficDataManager::validateIntersection(intersection);

    const traffic::SchedulerConfig config; // budget 120s, maxGreen 60s
    // Cycle 1: Northbound needs 80s -> capped at 60s (clears 30, leaves 10).
    //          Southbound needs 70s -> capped at 60s (clears 30, leaves 5).
    //          Remaining budget = 0 -> Eastbound & Westbound wait for Cycle 2.
    const traffic::SchedulePlan cycle1 =
        traffic::GreedyScheduler::buildSchedule(intersection, config);
    assert(cycle1.phases.size() == 2);
    assert(cycle1.phases[0].roadId == 1);
    assert(cycle1.phases[0].allocatedGreenSec == 60);
    assert(cycle1.phases[1].roadId == 2);
    assert(cycle1.phases[1].allocatedGreenSec == 60);

    std::ostringstream log1;
    std::streambuf* oldCout = std::cout.rdbuf(log1.rdbuf());
    traffic::TrafficLightController::executeCycle(intersection, cycle1, config.yellowSeconds);
    std::cout.rdbuf(oldCout);

    assert(intersection.roads[0].queuedCount() == 10);
    assert(intersection.roads[1].queuedCount() == 5);
    assert(intersection.roads[2].queuedCount() == 15);
    assert(intersection.roads[3].queuedCount() == 10);

    // Cycle 2: Northbound (10+18)/0.5=56, Eastbound (15+10)/0.5=50,
    //          Southbound (5+16)/0.5=42, Westbound (10+8)/0.5=36.
    //          Required green: 20 + 30 + 10 + 20 = 80s <= 120s -> all remaining clear!
    const traffic::SchedulePlan cycle2 =
        traffic::GreedyScheduler::buildSchedule(intersection, config);
    assert(cycle2.phases.size() == 4);
    assert(cycle2.phases[0].roadId == 1);
    assert(cycle2.phases[1].roadId == 3);
    assert(cycle2.phases[2].roadId == 2);
    assert(cycle2.phases[3].roadId == 4);

    std::ostringstream log2;
    oldCout = std::cout.rdbuf(log2.rdbuf());
    traffic::TrafficLightController::executeCycle(intersection, cycle2, config.yellowSeconds);
    std::cout.rdbuf(oldCout);

    for (const auto& road : intersection.roads) {
        assert(road.queuedCount() == 0);
    }
}

void testDeterministicTieBreakingEndToEnd() {
    traffic::Intersection intersection;
    intersection.intersectionName = "Tie-Break Junction";
    intersection.roads = {
        makeRoad(4, "Road D", 1, 0.0, 1.0, 4, 0, 15),
        makeRoad(9, "Road I", 1, 0.0, 1.0, 4, 0, 45),
        makeRoad(2, "Road B", 1, 0.0, 1.0, 4, 0, 45)
    };
    traffic::TrafficDataManager::validateIntersection(intersection);

    const traffic::SchedulerConfig config;
    const traffic::SchedulePlan plan =
        traffic::GreedyScheduler::buildSchedule(intersection, config);
    assert(plan.phases.size() == 3);
    assert(plan.phases[0].roadId == 2); // highest maxWait=45, lower roadId=2
    assert(plan.phases[1].roadId == 9); // highest maxWait=45, higher roadId=9
    assert(plan.phases[2].roadId == 4); // lower maxWait=15

    std::ostringstream log;
    std::streambuf* oldCout = std::cout.rdbuf(log.rdbuf());
    traffic::TrafficLightController::executeCycle(intersection, plan, config.yellowSeconds);
    std::cout.rdbuf(oldCout);

    verifyMutualExclusionAndTransitions(log.str(), {"Road B", "Road I", "Road D"});
}

void testZeroTrafficScenario() {
    traffic::Intersection intersection;
    intersection.intersectionName = "Empty Nighttime Junction";
    intersection.roads = {
        makeRoad(1, "North", 2, 0.0, 0.5, 0, 0, 0),
        makeRoad(2, "South", 2, 0.0, 0.5, 0, 0, 0)
    };
    traffic::TrafficDataManager::validateIntersection(intersection);

    const traffic::SchedulerConfig config;
    const traffic::SchedulePlan plan =
        traffic::GreedyScheduler::buildSchedule(intersection, config);
    assert(plan.phases.empty());

    const traffic::StrategyComparison report =
        traffic::WaitingTimeAnalyzer::compare(intersection, plan, config);
    assert(report.fixedTime.totalVehicles == 0);
    assert(report.greedy.totalVehicles == 0);
    assert(report.greedy.maxWaitSeconds == 0);

    std::ostringstream log;
    std::streambuf* oldCout = std::cout.rdbuf(log.rdbuf());
    traffic::TrafficLightController::executeCycle(intersection, plan, config.yellowSeconds);
    std::cout.rdbuf(oldCout);

    assert(log.str().find("Executing 0 scheduled phase(s).") != std::string::npos);
    assert(log.str().find(": GREEN") == std::string::npos);
    assert(intersection.activeRoadId == -1);
    assert(intersection.currentCycleTimeSec == 0);
}

} // namespace

int main() {
    testDefaultIntersectionPipeline();
    testManualCliInputIntegration();
    testAsymmetricEmptyApproachesScenario();
    testEmergencyPreemptionOverHeavyBacklog();
    testHeavyCongestionAndMultiCycleRecovery();
    testDeterministicTieBreakingEndToEnd();
    testZeroTrafficScenario();

    std::cout << "All system integration tests passed!\n";
    return 0;
}
