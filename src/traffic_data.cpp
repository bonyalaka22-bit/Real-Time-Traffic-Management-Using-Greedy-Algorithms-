#include "traffic_data.h"
#include <iostream>

namespace traffic {

int Road::queuedCount() const {
    return static_cast<int>(vehicles.size());
}

int Road::emergencyCount() const {
    int count = 0;
    for (const auto& vehicle : vehicles) {
        if (vehicle.isEmergency()) {
            ++count;
        }
    }
    return count;
}

Intersection TrafficDataManager::createDefaultIntersection() {
    Intersection intersection;
    intersection.intersectionName = "Central 4-Way Intersection";

    // Initial road layout (North, South, East, West).
    // TODO: Populate sample vehicles or load dynamic sensor feeds in implementation phase.
    intersection.roads = {
        {1, "Northbound Road", 2, 12.0, 0.50, {}},
        {2, "Southbound Road", 2,  8.0, 0.50, {}},
        {3, "Eastbound Road",  1,  6.0, 0.45, {}},
        {4, "Westbound Road",  2, 15.0, 0.55, {}}
    };

    return intersection;
}

Intersection TrafficDataManager::loadFromInput() {
    // TODO: Implement interactive/file-based road and vehicle input parsing.
    return createDefaultIntersection();
}

void TrafficDataManager::validateIntersection(Intersection& intersection) {
    for (auto& road : intersection.roads) {
        if (road.laneCount < 1) {
            road.laneCount = 1;
        }
        if (road.arrivalRatePerMin < 0.0) {
            road.arrivalRatePerMin = 0.0;
        }
        if (road.saturationFlowPerSec <= 0.0) {
            road.saturationFlowPerSec = 0.50;
        }
    }
}

void TrafficDataManager::printIntersectionState(const Intersection& intersection) {
    std::cout << "Intersection: " << intersection.intersectionName
              << " (" << intersection.roads.size() << " roads)\n";
    for (const auto& road : intersection.roads) {
        std::cout << "  Road #" << road.roadId << " [" << road.name << "] "
                  << "- Queued: " << road.queuedCount()
                  << ", Emergency: " << road.emergencyCount() << "\n";
    }
}

} // namespace traffic
