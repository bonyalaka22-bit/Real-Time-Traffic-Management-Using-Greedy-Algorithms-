#include "traffic_data.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <unordered_set>

namespace traffic {

namespace {

constexpr int kMaxRoadsPerIntersection = 50;
constexpr int kMaxLanesPerRoad = 50;
constexpr double kMaxArrivalRatePerMin = 10000.0;
constexpr double kMaxSaturationFlowPerSec = 100.0;
constexpr int kMaxWaitingVehiclesPerRoad = 10000;

std::string trim(const std::string& text) {
    const auto first = std::find_if_not(text.begin(), text.end(), [](unsigned char ch) {
        return std::isspace(ch) != 0;
    });
    if (first == text.end()) {
        return "";
    }
    const auto last = std::find_if_not(text.rbegin(), text.rend(), [](unsigned char ch) {
        return std::isspace(ch) != 0;
    }).base();
    return std::string(first, last);
}

std::string toLower(const std::string& text) {
    std::string result = text;
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return result;
}

bool tryParseInt(const std::string& text, int& outValue) {
    const std::string trimmed = trim(text);
    if (trimmed.empty()) {
        return false;
    }

    try {
        std::size_t idx = 0;
        const long long parsed = std::stoll(trimmed, &idx, 10);
        if (idx != trimmed.size()) {
            return false;
        }
        if (parsed < std::numeric_limits<int>::min() || parsed > std::numeric_limits<int>::max()) {
            return false;
        }
        outValue = static_cast<int>(parsed);
        return true;
    } catch (...) {
        return false;
    }
}

bool tryParseDouble(const std::string& text, double& outValue) {
    const std::string trimmed = trim(text);
    if (trimmed.empty()) {
        return false;
    }
    // Reject hex float literals like 0x10 that std::stod accepts.
    if (trimmed.find('x') != std::string::npos || trimmed.find('X') != std::string::npos) {
        return false;
    }

    try {
        std::size_t idx = 0;
        const double parsed = std::stod(trimmed, &idx);
        if (idx != trimmed.size() || !std::isfinite(parsed)) {
            return false;
        }
        outValue = parsed;
        return true;
    } catch (...) {
        return false;
    }
}

bool promptInt(std::istream& in,
               std::ostream& out,
               const std::string& prompt,
               int minVal,
               int maxVal,
               int& outValue) {
    while (true) {
        out << prompt;
        std::string line;
        if (!std::getline(in, line)) {
            return false;
        }

        int parsed = 0;
        if (!tryParseInt(line, parsed)) {
            out << "  [Invalid input] Please enter a valid integer.\n";
            continue;
        }
        if (parsed < minVal || parsed > maxVal) {
            if (maxVal == std::numeric_limits<int>::max()) {
                out << "  [Out of range] Value must be at least " << minVal << ".\n";
            } else {
                out << "  [Out of range] Value must be between "
                    << minVal << " and " << maxVal << ".\n";
            }
            continue;
        }

        outValue = parsed;
        return true;
    }
}

bool promptDouble(std::istream& in,
                  std::ostream& out,
                  const std::string& prompt,
                  double minVal,
                  bool inclusiveMin,
                  double maxVal,
                  double& outValue) {
    while (true) {
        out << prompt;
        std::string line;
        if (!std::getline(in, line)) {
            return false;
        }

        double parsed = 0.0;
        if (!tryParseDouble(line, parsed)) {
            out << "  [Invalid input] Please enter a valid numeric value.\n";
            continue;
        }

        const bool belowMin = inclusiveMin ? (parsed < minVal) : (parsed <= minVal);
        if (belowMin || parsed > maxVal) {
            out << "  [Out of range] Value must be "
                << (inclusiveMin ? ">= " : "> ") << minVal
                << " and <= " << maxVal << ".\n";
            continue;
        }

        outValue = parsed;
        return true;
    }
}

bool promptNonEmptyString(std::istream& in,
                          std::ostream& out,
                          const std::string& prompt,
                          std::string& outValue) {
    while (true) {
        out << prompt;
        std::string line;
        if (!std::getline(in, line)) {
            return false;
        }

        const std::string trimmed = trim(line);
        if (trimmed.empty()) {
            out << "  [Invalid input] Value cannot be empty.\n";
            continue;
        }

        outValue = trimmed;
        return true;
    }
}

std::vector<Vehicle> buildVehicleQueue(int waitingCount, int emergencyCount, int& nextVehicleId) {
    std::vector<Vehicle> vehicles;
    vehicles.reserve(static_cast<std::size_t>(waitingCount));

    // Place emergency vehicles ahead in the queue representation, followed by regular vehicles.
    for (int i = 0; i < waitingCount; ++i) {
        Vehicle vehicle;
        vehicle.id = nextVehicleId++;
        vehicle.type = (i < emergencyCount) ? VehicleType::EMERGENCY : VehicleType::CAR;
        vehicle.arrivalTimeSec = 0;
        vehicle.waitTimeSec = 0;
        vehicles.push_back(vehicle);
    }

    return vehicles;
}

} // namespace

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

    // Initial 4-way road layout (North, South, East, West) with representative sample queues.
    intersection.roads = {
        {1, "Northbound Road", 2, 12.0, 0.50, {
            {1,  VehicleType::CAR,        0, 25},
            {2,  VehicleType::BUS,        2, 23},
            {3,  VehicleType::CAR,        5, 20},
            {4,  VehicleType::MOTORCYCLE, 8, 17},
            {5,  VehicleType::TRUCK,     10, 15}
        }},
        {2, "Southbound Road", 2,  8.0, 0.50, {
            {6,  VehicleType::CAR,        1, 24},
            {7,  VehicleType::MOTORCYCLE, 6, 19},
            {8,  VehicleType::CAR,        9, 16}
        }},
        {3, "Eastbound Road",  1,  6.0, 0.45, {
            {9,  VehicleType::CAR,        0, 25},
            {10, VehicleType::EMERGENCY,  3, 22},
            {11, VehicleType::CAR,        7, 18},
            {12, VehicleType::BUS,       11, 14}
        }},
        {4, "Westbound Road",  2, 15.0, 0.55, {
            {13, VehicleType::TRUCK,      0, 25},
            {14, VehicleType::CAR,        2, 23},
            {15, VehicleType::BUS,        4, 21},
            {16, VehicleType::CAR,        6, 19},
            {17, VehicleType::MOTORCYCLE, 8, 17},
            {18, VehicleType::CAR,       10, 15},
            {19, VehicleType::CAR,       12, 13}
        }}
    };

    return intersection;
}

Intersection TrafficDataManager::loadFromInput() {
    Intersection intersection;
    std::cout << "\n--- Traffic Data Input ---\n";
    std::cout << "Enter Intersection Name (press Enter for default \""
              << intersection.intersectionName << "\"): ";

    std::string nameLine;
    if (!std::getline(std::cin, nameLine)) {
        std::cout << "\n[Warning] Input stream ended before reading intersection data.\n";
        return intersection;
    }
    const std::string trimmedName = trim(nameLine);
    if (!trimmedName.empty()) {
        intersection.intersectionName = trimmedName;
    }

    int roadCount = 0;
    if (!promptInt(std::cin, std::cout,
                   "Enter number of incoming roads (1-"
                       + std::to_string(kMaxRoadsPerIntersection) + "): ",
                   1, kMaxRoadsPerIntersection, roadCount)) {
        std::cout << "\n[Warning] Input stream ended before reading road count.\n";
        return intersection;
    }

    intersection.roads.reserve(static_cast<std::size_t>(roadCount));
    std::unordered_set<int> usedRoadIds;
    std::unordered_set<std::string> usedRoadNames;
    int nextVehicleId = 1;

    for (int i = 0; i < roadCount; ++i) {
        std::cout << "\n[Road " << (i + 1) << " of " << roadCount << "]\n";
        Road road;

        while (true) {
            if (!promptInt(std::cin, std::cout,
                           "  Enter Road ID (positive integer): ",
                           1, std::numeric_limits<int>::max(), road.roadId)) {
                std::cout << "\n[Warning] Input stream ended while reading Road ID. Returning collected data.\n";
                return intersection;
            }
            if (usedRoadIds.count(road.roadId) != 0) {
                std::cout << "  [Duplicate ID] Road ID " << road.roadId
                          << " is already assigned. Please enter a unique ID.\n";
                continue;
            }
            break;
        }

        while (true) {
            if (!promptNonEmptyString(std::cin, std::cout,
                                      "  Enter Road Name (e.g., Northbound Road): ",
                                      road.name)) {
                std::cout << "\n[Warning] Input stream ended while reading Road Name. Returning collected data.\n";
                return intersection;
            }
            const std::string lowerName = toLower(road.name);
            if (usedRoadNames.count(lowerName) != 0) {
                std::cout << "  [Duplicate Name] Road name \"" << road.name
                          << "\" already exists. Please enter a unique name.\n";
                continue;
            }
            break;
        }

        if (!promptInt(std::cin, std::cout,
                       "  Enter number of lanes (1-" + std::to_string(kMaxLanesPerRoad) + "): ",
                       1, kMaxLanesPerRoad, road.laneCount)) {
            std::cout << "\n[Warning] Input stream ended while reading lane count. Returning collected data.\n";
            return intersection;
        }

        if (!promptDouble(std::cin, std::cout,
                          "  Enter arrival rate (vehicles/min, >= 0): ",
                          0.0, true, kMaxArrivalRatePerMin, road.arrivalRatePerMin)) {
            std::cout << "\n[Warning] Input stream ended while reading arrival rate. Returning collected data.\n";
            return intersection;
        }

        if (!promptDouble(std::cin, std::cout,
                          "  Enter saturation flow rate (vehicles/sec, > 0): ",
                          0.0, false, kMaxSaturationFlowPerSec, road.saturationFlowPerSec)) {
            std::cout << "\n[Warning] Input stream ended while reading saturation flow. Returning collected data.\n";
            return intersection;
        }

        int waitingCount = 0;
        if (!promptInt(std::cin, std::cout,
                       "  Enter number of waiting vehicles (0-"
                           + std::to_string(kMaxWaitingVehiclesPerRoad) + "): ",
                       0, kMaxWaitingVehiclesPerRoad, waitingCount)) {
            std::cout << "\n[Warning] Input stream ended while reading waiting vehicles. Returning collected data.\n";
            return intersection;
        }

        int emergencyCount = 0;
        if (waitingCount > 0) {
            if (!promptInt(std::cin, std::cout,
                           "  Enter number of emergency vehicles among waiting vehicles (0-"
                               + std::to_string(waitingCount) + "): ",
                           0, waitingCount, emergencyCount)) {
                std::cout << "\n[Warning] Input stream ended while reading emergency count. Returning collected data.\n";
                return intersection;
            }
        }

        road.vehicles = buildVehicleQueue(waitingCount, emergencyCount, nextVehicleId);
        usedRoadIds.insert(road.roadId);
        usedRoadNames.insert(toLower(road.name));
        intersection.roads.push_back(road);
    }

    validateIntersection(intersection);
    return intersection;
}

void TrafficDataManager::validateIntersection(Intersection& intersection) {
    intersection.intersectionName = trim(intersection.intersectionName);
    if (intersection.intersectionName.empty()) {
        intersection.intersectionName = "Central 4-Way Intersection";
    }
    if (intersection.currentCycleTimeSec < 0) {
        intersection.currentCycleTimeSec = 0;
    }

    std::unordered_set<int> usedRoadIds;
    int nextRoadId = 1;
    int nextVehicleId = 1;

    for (auto& road : intersection.roads) {
        if (road.roadId < 1 || usedRoadIds.count(road.roadId) != 0) {
            while (usedRoadIds.count(nextRoadId) != 0) {
                ++nextRoadId;
            }
            road.roadId = nextRoadId++;
        }
        usedRoadIds.insert(road.roadId);

        road.name = trim(road.name);
        if (road.name.empty()) {
            road.name = "Road #" + std::to_string(road.roadId);
        }

        if (road.laneCount < 1) {
            road.laneCount = 1;
        }
        if (!std::isfinite(road.arrivalRatePerMin) || road.arrivalRatePerMin < 0.0) {
            road.arrivalRatePerMin = 0.0;
        }
        if (!std::isfinite(road.saturationFlowPerSec) || road.saturationFlowPerSec <= 0.0) {
            road.saturationFlowPerSec = 0.50;
        }

        for (auto& vehicle : road.vehicles) {
            if (vehicle.id < 1) {
                vehicle.id = nextVehicleId++;
            } else if (vehicle.id >= nextVehicleId) {
                nextVehicleId = vehicle.id + 1;
            }
            if (vehicle.arrivalTimeSec < 0) {
                vehicle.arrivalTimeSec = 0;
            }
            if (vehicle.waitTimeSec < 0) {
                vehicle.waitTimeSec = 0;
            }
        }
    }

    if (intersection.activeRoadId != -1 && usedRoadIds.count(intersection.activeRoadId) == 0) {
        intersection.activeRoadId = -1;
    }
}

void TrafficDataManager::printIntersectionState(const Intersection& intersection) {
    const std::ios::fmtflags savedFlags = std::cout.flags();
    const std::streamsize savedPrecision = std::cout.precision();

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Intersection: " << intersection.intersectionName
              << " (" << intersection.roads.size() << " roads)\n";

    if (intersection.roads.empty()) {
        std::cout << "  (No roads configured)\n";
    } else {
        int totalQueued = 0;
        int totalEmergency = 0;
        for (const auto& road : intersection.roads) {
            const int queued = road.queuedCount();
            const int emergency = road.emergencyCount();
            totalQueued += queued;
            totalEmergency += emergency;

            std::cout << "  Road #" << road.roadId << " [" << road.name << "] "
                      << "- Lanes: " << road.laneCount
                      << ", Arrival: " << road.arrivalRatePerMin << "/min"
                      << ", SatFlow: " << road.saturationFlowPerSec << "/s"
                      << ", Queued: " << queued
                      << ", Emergency: " << emergency << "\n";
        }
        std::cout << "  Total Waiting Vehicles: " << totalQueued
                  << " (Emergency: " << totalEmergency << ")\n";
    }

    std::cout.flags(savedFlags);
    std::cout.precision(savedPrecision);
}

} // namespace traffic
