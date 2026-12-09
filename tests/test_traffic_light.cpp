#include "traffic_light.h"
#include <cassert>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

traffic::Road makeRoad(int id,
                       const std::string& name,
                       int queued,
                       double saturationFlow) {
    traffic::Road road;
    road.roadId = id;
    road.name = name;
    road.saturationFlowPerSec = saturationFlow;
    for (int i = 0; i < queued; ++i) {
        traffic::Vehicle vehicle;
        vehicle.id = i + 1;
        road.vehicles.push_back(vehicle);
    }
    return road;
}

void testTransitionsQueueDischargeAndExclusiveGreen() {
    traffic::Intersection intersection;
    intersection.roads = {
        makeRoad(1, "North", 4, 0.5),
        makeRoad(2, "East", 3, 1.0)
    };

    traffic::SchedulePlan plan;
    plan.phases = {
        {1, "North", 10.0, 4, 2, false},
        {2, "East", 8.0, 2, 2, false}
    };

    std::ostringstream output;
    std::streambuf* previous = std::cout.rdbuf(output.rdbuf());
    traffic::TrafficLightController::executeCycle(intersection, plan, 3);
    std::cout.rdbuf(previous);

    assert(intersection.roads[0].queuedCount() == 2);
    assert(intersection.roads[1].queuedCount() == 1);
    assert(intersection.activeRoadId == -1);
    assert(intersection.currentCycleTimeSec == 0);

    const std::string report = output.str();
    assert(report.find("Road #1 [North]: GREEN (4s remaining)") != std::string::npos);
    assert(report.find("Road #1 [North]: YELLOW (3s remaining)") != std::string::npos);
    assert(report.find("Road #1 [North]: RED") != std::string::npos);
    assert(report.find("Road #2 [East]: GREEN (2s remaining)") != std::string::npos);

    std::istringstream lines(report);
    std::string line;
    int greenSignalsInSnapshot = 0;
    while (std::getline(lines, line)) {
        if (line.find("[TrafficLightController] Current signal status:") != std::string::npos) {
            greenSignalsInSnapshot = 0;
        } else if (line.find(": GREEN") != std::string::npos) {
            ++greenSignalsInSnapshot;
            assert(greenSignalsInSnapshot <= 1);
        }
    }
}

void testInvalidScheduleDoesNotMutateIntersection() {
    traffic::Intersection intersection;
    intersection.roads.push_back(makeRoad(1, "North", 3, 1.0));

    traffic::SchedulePlan plan;
    plan.phases = {
        {1, "North", 10.0, 2, 2, false},
        {2, "Missing", 5.0, 2, 2, false}
    };

    bool threw = false;
    try {
        traffic::TrafficLightController::executeCycle(intersection, plan, 2);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);
    assert(intersection.roads[0].queuedCount() == 3);
    assert(intersection.activeRoadId == -1);
}

void testRejectsNegativeYellowDuration() {
    traffic::Intersection intersection;
    bool threw = false;
    try {
        traffic::TrafficLightController::executeCycle(
            intersection, traffic::SchedulePlan{}, -1);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);
}

} // namespace

int main() {
    testTransitionsQueueDischargeAndExclusiveGreen();
    testInvalidScheduleDoesNotMutateIntersection();
    testRejectsNegativeYellowDuration();
    std::cout << "All TrafficLightController unit tests passed!\n";
    return 0;
}
