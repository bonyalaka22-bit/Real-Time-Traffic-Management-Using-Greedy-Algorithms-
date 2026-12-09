#ifndef TRAFFIC_LIGHT_H
#define TRAFFIC_LIGHT_H

#include "greedy_algorithm.h"
#include "traffic_data.h"
#include <string>

namespace traffic {

/**
 * @brief Three-aspect traffic light states for an intersection road.
 */
enum class SignalState {
    RED,
    YELLOW,
    GREEN
};

/**
 * @brief Runtime signal status snapshot for one road.
 */
struct RoadSignalStatus {
    int roadId = 0;
    SignalState state = SignalState::RED;
    int remainingSeconds = 0;
};

/**
 * @brief Signal execution component.
 *
 * Interaction Contract:
 *  - Receives the ordered `SchedulePlan` from `GreedyScheduler`.
 *  - Serves one scheduled road at a time, keeping all other roads RED.
 *  - Transitions each scheduled road through GREEN -> YELLOW -> RED.
 *  - Uses each phase's allocated green duration and the supplied yellow duration.
 *  - Mutates the `Intersection` road queues as vehicles discharge.
 */
class TrafficLightController {
public:
    /**
     * @brief Executes one full signal cycle on the intersection using the greedy plan.
     */
    static void executeCycle(Intersection& intersection,
                             const SchedulePlan& plan,
                             int yellowSeconds);

    /**
     * @brief Converts a SignalState enum to a human-readable string.
     */
    static std::string toString(SignalState state);
};

} // namespace traffic

#endif // TRAFFIC_LIGHT_H
