#include "traffic_data.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>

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

void testRoadCounts() {
    traffic::Road emptyRoad;
    assert(emptyRoad.queuedCount() == 0);
    assert(emptyRoad.emergencyCount() == 0);

    traffic::Road busyRoad;
    busyRoad.roadId = 1;
    busyRoad.name = "Test Road";
    busyRoad.vehicles = {
        {1, traffic::VehicleType::CAR, 0, 10},
        {2, traffic::VehicleType::EMERGENCY, 1, 9},
        {3, traffic::VehicleType::BUS, 2, 8},
        {4, traffic::VehicleType::TRUCK, 3, 7},
        {5, traffic::VehicleType::EMERGENCY, 4, 6},
        {6, traffic::VehicleType::MOTORCYCLE, 5, 5}
    };
    assert(busyRoad.queuedCount() == 6);
    assert(busyRoad.emergencyCount() == 2);
}

void testCreateDefaultIntersection() {
    const traffic::Intersection intersection = traffic::TrafficDataManager::createDefaultIntersection();
    assert(!intersection.intersectionName.empty());
    assert(intersection.roads.size() == 4);

    int totalVehicles = 0;
    int totalEmergency = 0;
    for (const auto& road : intersection.roads) {
        assert(road.roadId > 0);
        assert(!road.name.empty());
        assert(road.laneCount >= 1);
        assert(road.arrivalRatePerMin >= 0.0);
        assert(road.saturationFlowPerSec > 0.0);
        totalVehicles += road.queuedCount();
        totalEmergency += road.emergencyCount();
    }
    assert(totalVehicles > 0);
    assert(totalEmergency == 1);
}

void testValidateIntersection() {
    traffic::Intersection intersection;
    intersection.intersectionName = "   ";
    intersection.currentCycleTimeSec = -15;
    intersection.activeRoadId = 999; // Non-existent road ID

    traffic::Road invalidRoad1;
    invalidRoad1.roadId = 0;
    invalidRoad1.name = "  ";
    invalidRoad1.laneCount = 0;
    invalidRoad1.arrivalRatePerMin = -4.5;
    invalidRoad1.saturationFlowPerSec = 0.0;
    invalidRoad1.vehicles = {{0, traffic::VehicleType::CAR, -3, -8}};

    traffic::Road invalidRoad2;
    invalidRoad2.roadId = 1; // Collides with normalized invalidRoad1 (id=1)
    invalidRoad2.name = "  East Approach  ";
    invalidRoad2.laneCount = -2;
    invalidRoad2.arrivalRatePerMin = std::numeric_limits<double>::quiet_NaN();
    invalidRoad2.saturationFlowPerSec = std::numeric_limits<double>::infinity();

    intersection.roads = {invalidRoad1, invalidRoad2};
    traffic::TrafficDataManager::validateIntersection(intersection);

    assert(intersection.intersectionName == "Central 4-Way Intersection");
    assert(intersection.currentCycleTimeSec == 0);
    assert(intersection.activeRoadId == -1);

    assert(intersection.roads[0].roadId == 1);
    assert(intersection.roads[0].name == "Road #1");
    assert(intersection.roads[0].laneCount == 1);
    assert(intersection.roads[0].arrivalRatePerMin == 0.0);
    assert(std::abs(intersection.roads[0].saturationFlowPerSec - 0.50) < 1e-9);
    assert(intersection.roads[0].vehicles[0].id >= 1);
    assert(intersection.roads[0].vehicles[0].arrivalTimeSec == 0);
    assert(intersection.roads[0].vehicles[0].waitTimeSec == 0);

    assert(intersection.roads[1].roadId == 2);
    assert(intersection.roads[1].name == "East Approach");
    assert(intersection.roads[1].laneCount == 1);
    assert(intersection.roads[1].arrivalRatePerMin == 0.0);
    assert(std::abs(intersection.roads[1].saturationFlowPerSec - 0.50) < 1e-9);

    // Valid activeRoadId should be preserved.
    intersection.activeRoadId = 2;
    traffic::TrafficDataManager::validateIntersection(intersection);
    assert(intersection.activeRoadId == 2);
}

void testLoadFromInputValidMultiRoad() {
    const std::string input =
        "City Center Junction\n"
        "3\n"
        "101\n"
        "North Avenue\n"
        "2\n"
        "14.5\n"
        "0.60\n"
        "5\n"
        "1\n"
        "102\n"
        "South Boulevard\n"
        "3\n"
        "20\n"
        "0.75\n"
        "0\n"
        "103\n"
        "East Street\n"
        "1\n"
        "8.25\n"
        "0.40\n"
        "3\n"
        "2\n";

    std::istringstream fakeIn(input);
    std::ostringstream fakeOut;
    traffic::Intersection loaded;
    {
        StreamRedirect redirect(fakeIn, fakeOut);
        loaded = traffic::TrafficDataManager::loadFromInput();
    }

    assert(loaded.intersectionName == "City Center Junction");
    assert(loaded.roads.size() == 3);

    assert(loaded.roads[0].roadId == 101);
    assert(loaded.roads[0].name == "North Avenue");
    assert(loaded.roads[0].laneCount == 2);
    assert(std::abs(loaded.roads[0].arrivalRatePerMin - 14.5) < 1e-9);
    assert(std::abs(loaded.roads[0].saturationFlowPerSec - 0.60) < 1e-9);
    assert(loaded.roads[0].queuedCount() == 5);
    assert(loaded.roads[0].emergencyCount() == 1);

    assert(loaded.roads[1].roadId == 102);
    assert(loaded.roads[1].name == "South Boulevard");
    assert(loaded.roads[1].laneCount == 3);
    assert(loaded.roads[1].queuedCount() == 0);
    assert(loaded.roads[1].emergencyCount() == 0);

    assert(loaded.roads[2].roadId == 103);
    assert(loaded.roads[2].name == "East Street");
    assert(loaded.roads[2].queuedCount() == 3);
    assert(loaded.roads[2].emergencyCount() == 2);
}

void testLoadFromInputHandlesInvalidInputs() {
    const std::string input =
        "\n"                // Blank intersection name -> uses default
        "abc\n"             // Invalid road count (non-numeric)
        "0\n"               // Invalid road count (out of range)
        "99\n"              // Invalid road count (> 50)
        "2\n"               // Valid road count = 2
        // Road 1:
        "north\n"           // Invalid road ID (text)
        "-5\n"              // Invalid road ID (negative)
        "12abc\n"           // Invalid road ID (trailing garbage)
        "10\n"              // Valid road ID = 10
        "   \n"             // Invalid road name (whitespace)
        "Main Street\n"     // Valid road name
        "0\n"               // Invalid lane count
        "1.5\n"             // Invalid lane count (float)
        "2\n"               // Valid lane count = 2
        "fast\n"            // Invalid arrival rate
        "-3.0\n"            // Invalid arrival rate (negative)
        "nan\n"             // Invalid arrival rate (NaN)
        "11.5\n"            // Valid arrival rate
        "0\n"               // Invalid saturation flow (must be > 0)
        "0x10\n"            // Invalid saturation flow (hex)
        "0.55\n"            // Valid saturation flow
        "-4\n"              // Invalid waiting vehicle count
        "4\n"               // Valid waiting vehicle count = 4
        "-1\n"              // Invalid emergency count (< 0)
        "5\n"               // Invalid emergency count (> waitingCount)
        "1\n"               // Valid emergency count = 1
        // Road 2:
        "10\n"              // Duplicate road ID
        "20\n"              // Valid unique road ID = 20
        "main street\n"     // Duplicate road name (case-insensitive)
        "Oak Avenue\n"      // Valid unique road name
        "1\n"               // Valid lane count
        "6.0\n"             // Valid arrival rate
        "0.45\n"            // Valid saturation flow
        "2\n"               // Valid waiting count
        "0\n";              // Valid emergency count

    std::istringstream fakeIn(input);
    std::ostringstream fakeOut;
    traffic::Intersection loaded;
    {
        StreamRedirect redirect(fakeIn, fakeOut);
        loaded = traffic::TrafficDataManager::loadFromInput();
    }

    const std::string output = fakeOut.str();
    assert(output.find("[Invalid input]") != std::string::npos);
    assert(output.find("[Out of range]") != std::string::npos);
    assert(output.find("[Duplicate ID]") != std::string::npos);
    assert(output.find("[Duplicate Name]") != std::string::npos);

    assert(loaded.intersectionName == "Central 4-Way Intersection");
    assert(loaded.roads.size() == 2);
    assert(loaded.roads[0].roadId == 10);
    assert(loaded.roads[0].name == "Main Street");
    assert(loaded.roads[0].laneCount == 2);
    assert(std::abs(loaded.roads[0].arrivalRatePerMin - 11.5) < 1e-9);
    assert(std::abs(loaded.roads[0].saturationFlowPerSec - 0.55) < 1e-9);
    assert(loaded.roads[0].queuedCount() == 4);
    assert(loaded.roads[0].emergencyCount() == 1);

    assert(loaded.roads[1].roadId == 20);
    assert(loaded.roads[1].name == "Oak Avenue");
    assert(loaded.roads[1].queuedCount() == 2);
    assert(loaded.roads[1].emergencyCount() == 0);
}

void testLoadFromInputEofSafety() {
    std::istringstream emptyIn("");
    std::ostringstream fakeOut;
    traffic::Intersection emptyLoaded;
    {
        StreamRedirect redirect(emptyIn, fakeOut);
        emptyLoaded = traffic::TrafficDataManager::loadFromInput();
    }
    assert(emptyLoaded.roads.empty());
    assert(fakeOut.str().find("[Warning]") != std::string::npos);
}

void testPrintIntersectionState() {
    const traffic::Intersection intersection = traffic::TrafficDataManager::createDefaultIntersection();
    std::istringstream fakeIn("");
    std::ostringstream fakeOut;

    const std::streamsize initialPrecision = std::cout.precision();
    {
        StreamRedirect redirect(fakeIn, fakeOut);
        traffic::TrafficDataManager::printIntersectionState(intersection);
    }
    assert(std::cout.precision() == initialPrecision);

    const std::string printed = fakeOut.str();
    assert(printed.find("Central 4-Way Intersection") != std::string::npos);
    assert(printed.find("Northbound Road") != std::string::npos);
    assert(printed.find("Total Waiting Vehicles: 19 (Emergency: 1)") != std::string::npos);
}

} // namespace

int main() {
    testRoadCounts();
    testCreateDefaultIntersection();
    testValidateIntersection();
    testLoadFromInputValidMultiRoad();
    testLoadFromInputHandlesInvalidInputs();
    testLoadFromInputEofSafety();
    testPrintIntersectionState();

    std::cout << "All TrafficDataManager unit tests passed!\n";
    return 0;
}
