#ifndef TRAFFIC_DATA_H
#define TRAFFIC_DATA_H

#include <string>
#include <vector>

namespace traffic {

/**
 * @brief Supported vehicle classifications entering the intersection.
 */
enum class VehicleType {
    CAR,
    MOTORCYCLE,
    BUS,
    TRUCK,
    EMERGENCY
};

/**
 * @brief Data structure representing an individual vehicle in a road queue.
 */
struct Vehicle {
    int id = 0;
    VehicleType type = VehicleType::CAR;
    int arrivalTimeSec = 0;  ///< Simulation timestamp when vehicle entered the queue
    int waitTimeSec = 0;     ///< Accumulated waiting duration in seconds

    bool isEmergency() const {
        return type == VehicleType::EMERGENCY;
    }
};

/**
 * @brief Data structure representing one incoming road/approach at an intersection.
 */
struct Road {
    int roadId = 0;
    std::string name;
    int laneCount = 1;
    double arrivalRatePerMin = 0.0;    ///< Average incoming vehicles per minute
    double saturationFlowPerSec = 0.5; ///< Vehicles discharged per second during GREEN
    std::vector<Vehicle> vehicles;     ///< FIFO queue of currently waiting vehicles

    int queuedCount() const;
    int emergencyCount() const;
};

/**
 * @brief Intersection model aggregating all incoming roads and cycle state.
 */
struct Intersection {
    std::string intersectionName = "Central 4-Way Intersection";
    std::vector<Road> roads;
    int activeRoadId = -1;       ///< Currently served road (-1 if all RED)
    int currentCycleTimeSec = 0; ///< Elapsed time within current signal cycle
};

/**
 * @brief Component interface responsible for constructing and validating intersection data.
 */
class TrafficDataManager {
public:
    /**
     * @brief Builds a baseline intersection model with sample road and vehicle data.
     */
    static Intersection createDefaultIntersection();

    /**
     * @brief Reads road and vehicle counts from user input.
     */
    static Intersection loadFromInput();

    /**
     * @brief Ensures road parameters and vehicle counts remain within valid bounds.
     */
    static void validateIntersection(Intersection& intersection);

    /**
     * @brief Displays a formatted snapshot of all roads and queued vehicles.
     */
    static void printIntersectionState(const Intersection& intersection);
};

} // namespace traffic

#endif // TRAFFIC_DATA_H
