#include "traffic_light.h"
#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

namespace traffic {

namespace {

void printStatus(const Intersection& intersection,
                 const std::vector<RoadSignalStatus>& statuses) {
    std::cout << "[TrafficLightController] Current signal status:\n";
    for (std::size_t i = 0; i < intersection.roads.size(); ++i) {
        const Road& road = intersection.roads[i];
        const RoadSignalStatus& status = statuses[i];
        std::cout << "  Road #" << road.roadId << " [" << road.name << "]: "
                  << TrafficLightController::toString(status.state);
        if (status.state != SignalState::RED) {
            std::cout << " (" << status.remainingSeconds << "s remaining)";
        }
        std::cout << "\n";
    }
}

std::size_t findRoadIndex(const Intersection& intersection,
                          const SignalPhasePlan& phase) {
    for (std::size_t i = 0; i < intersection.roads.size(); ++i) {
        const Road& road = intersection.roads[i];
        if (road.roadId == phase.roadId && road.name == phase.roadName) {
            return i;
        }
    }
    throw std::invalid_argument("schedule phase refers to an unknown road");
}

} // namespace

std::string TrafficLightController::toString(SignalState state) {
    switch (state) {
        case SignalState::RED:    return "RED";
        case SignalState::YELLOW: return "YELLOW";
        case SignalState::GREEN:  return "GREEN";
    }
    return "UNKNOWN";
}

void TrafficLightController::executeCycle(Intersection& intersection,
                                          const SchedulePlan& plan,
                                          int yellowSeconds) {
    if (yellowSeconds < 0) {
        throw std::invalid_argument("yellow duration must be non-negative");
    }

    long long elapsedSeconds = 0;
    for (const SignalPhasePlan& phase : plan.phases) {
        if (phase.allocatedGreenSec <= 0) {
            throw std::invalid_argument("green duration must be positive");
        }
        const Road& road = intersection.roads[findRoadIndex(intersection, phase)];
        if (!std::isfinite(road.saturationFlowPerSec)
            || road.saturationFlowPerSec <= 0.0) {
            throw std::invalid_argument("road saturation flow must be finite and positive");
        }
        elapsedSeconds += static_cast<long long>(phase.allocatedGreenSec)
                          + yellowSeconds;
        if (elapsedSeconds > std::numeric_limits<int>::max()) {
            throw std::overflow_error("signal cycle duration exceeds supported range");
        }
    }

    std::vector<RoadSignalStatus> statuses(intersection.roads.size());
    for (std::size_t i = 0; i < intersection.roads.size(); ++i) {
        statuses[i].roadId = intersection.roads[i].roadId;
    }
    intersection.activeRoadId = -1;
    intersection.currentCycleTimeSec = 0;

    std::cout << "[TrafficLightController] Executing "
              << plan.phases.size() << " scheduled phase(s).\n";
    printStatus(intersection, statuses);

    elapsedSeconds = 0;
    for (const SignalPhasePlan& phase : plan.phases) {
        const std::size_t roadIndex = findRoadIndex(intersection, phase);
        Road& road = intersection.roads[roadIndex];

        for (RoadSignalStatus& status : statuses) {
            status.state = SignalState::RED;
            status.remainingSeconds = 0;
        }
        statuses[roadIndex].state = SignalState::GREEN;
        statuses[roadIndex].remainingSeconds = phase.allocatedGreenSec;
        intersection.activeRoadId = phase.roadId;
        intersection.currentCycleTimeSec = static_cast<int>(elapsedSeconds);
        printStatus(intersection, statuses);

        const double dischargeCapacity =
            static_cast<double>(phase.allocatedGreenSec) * road.saturationFlowPerSec;
        const std::size_t discharged =
            dischargeCapacity >= static_cast<double>(road.vehicles.size())
                ? road.vehicles.size()
                : static_cast<std::size_t>(dischargeCapacity);
        road.vehicles.erase(road.vehicles.begin(),
                            road.vehicles.begin() + static_cast<std::ptrdiff_t>(discharged));

        elapsedSeconds += phase.allocatedGreenSec;
        statuses[roadIndex].state = SignalState::YELLOW;
        statuses[roadIndex].remainingSeconds = yellowSeconds;
        intersection.currentCycleTimeSec = static_cast<int>(elapsedSeconds);
        printStatus(intersection, statuses);

        elapsedSeconds += yellowSeconds;
        statuses[roadIndex].state = SignalState::RED;
        statuses[roadIndex].remainingSeconds = 0;
        intersection.activeRoadId = -1;
        intersection.currentCycleTimeSec = static_cast<int>(elapsedSeconds);
        printStatus(intersection, statuses);
    }

    intersection.activeRoadId = -1;
    intersection.currentCycleTimeSec = 0;
}

} // namespace traffic
