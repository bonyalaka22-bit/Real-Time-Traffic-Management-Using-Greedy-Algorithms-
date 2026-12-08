#include "traffic_light.h"
#include <iostream>

namespace traffic {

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
    // TODO: Iterate through plan.phases, transition GREEN -> YELLOW -> RED,
    // and dequeue discharged vehicles from matching roads in intersection.
    (void)intersection;
    (void)yellowSeconds;
    std::cout << "[TrafficLightController] Ready to execute "
              << plan.phases.size() << " scheduled phase(s).\n";
}

} // namespace traffic
