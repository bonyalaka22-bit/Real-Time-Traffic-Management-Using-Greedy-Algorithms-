#include "greedy_algorithm.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <queue>
#include <stdexcept>
#include <vector>

namespace traffic {

namespace {

struct RoadAnalysis {
    double priorityScore = 0.0;
    int maxWaitSeconds = 0;
    int emergencyCount = 0;
};

RoadAnalysis analyzeRoad(const Road& road, const SchedulerConfig& config) {
    if (!std::isfinite(config.emergencyWeight) || config.emergencyWeight < 0.0) {
        throw std::invalid_argument("emergencyWeight must be finite and non-negative");
    }
    if (!std::isfinite(road.arrivalRatePerMin) || road.arrivalRatePerMin < 0.0) {
        throw std::invalid_argument("road arrival rate must be finite and non-negative");
    }
    if (!std::isfinite(road.saturationFlowPerSec) || road.saturationFlowPerSec <= 0.0) {
        throw std::invalid_argument("road saturation flow must be finite and positive");
    }

    RoadAnalysis analysis;
    for (const Vehicle& vehicle : road.vehicles) {
        if (vehicle.waitTimeSec < 0) {
            throw std::invalid_argument("vehicle wait time must be non-negative");
        }
        analysis.maxWaitSeconds = std::max(analysis.maxWaitSeconds, vehicle.waitTimeSec);
        if (vehicle.isEmergency()) {
            ++analysis.emergencyCount;
        }
    }

    const double demandVehicleCount =
        static_cast<double>(road.queuedCount()) + road.arrivalRatePerMin;
    analysis.priorityScore =
        demandVehicleCount / road.saturationFlowPerSec
        + config.emergencyWeight * analysis.emergencyCount;
    if (!std::isfinite(analysis.priorityScore)) {
        throw std::overflow_error("road priority score is not finite");
    }
    return analysis;
}

void validateConfig(const SchedulerConfig& config) {
    if (config.totalCycleSeconds < 0
        || config.minGreenSeconds <= 0
        || config.maxGreenSeconds < config.minGreenSeconds
        || config.yellowSeconds < 0) {
        throw std::invalid_argument("scheduler timing configuration is invalid");
    }
    if (!std::isfinite(config.emergencyWeight) || config.emergencyWeight < 0.0) {
        throw std::invalid_argument("emergencyWeight must be finite and non-negative");
    }
}

struct QueueEntry {
    const Road* road = nullptr;
    double priorityScore = 0.0;
    int maxWaitSeconds = 0;
    int emergencyCount = 0;
    int desiredGreenSeconds = 0;
    std::size_t inputOrder = 0;
};

struct LowerPriorityFirst {
    bool operator()(const QueueEntry& lhs, const QueueEntry& rhs) const {
        if (lhs.priorityScore != rhs.priorityScore) {
            return lhs.priorityScore < rhs.priorityScore;
        }
        if (lhs.maxWaitSeconds != rhs.maxWaitSeconds) {
            return lhs.maxWaitSeconds < rhs.maxWaitSeconds;
        }
        if (lhs.road->roadId != rhs.road->roadId) {
            return lhs.road->roadId > rhs.road->roadId;
        }
        if (lhs.road->name != rhs.road->name) {
            return lhs.road->name > rhs.road->name;
        }
        return lhs.inputOrder > rhs.inputOrder;
    }
};

int estimateGreenSeconds(const Road& road, int minGreenSeconds, int maxGreenSeconds) {
    const double requiredSeconds =
        std::ceil(static_cast<double>(road.queuedCount()) / road.saturationFlowPerSec);
    if (requiredSeconds >= maxGreenSeconds) {
        return maxGreenSeconds;
    }
    return std::max(minGreenSeconds, static_cast<int>(requiredSeconds));
}

int estimateClearedVehicles(const Road& road, int greenSeconds) {
    const double cleared =
        std::floor(static_cast<double>(greenSeconds) * road.saturationFlowPerSec);
    if (cleared >= road.queuedCount()) {
        return road.queuedCount();
    }
    return std::max(0, static_cast<int>(cleared));
}

} // namespace

double GreedyScheduler::computeRoadPriority(const Road& road, const SchedulerConfig& config) {
    return analyzeRoad(road, config).priorityScore;
}

SchedulePlan GreedyScheduler::buildSchedule(const Intersection& intersection,
                                            const SchedulerConfig& config) {
    validateConfig(config);

    SchedulePlan plan;
    std::priority_queue<QueueEntry, std::vector<QueueEntry>, LowerPriorityFirst> roadsByPriority;

    for (std::size_t i = 0; i < intersection.roads.size(); ++i) {
        const Road& road = intersection.roads[i];
        if (road.vehicles.empty()) {
            continue;
        }

        const RoadAnalysis analysis = analyzeRoad(road, config);
        roadsByPriority.push({
            &road,
            analysis.priorityScore,
            analysis.maxWaitSeconds,
            analysis.emergencyCount,
            estimateGreenSeconds(road, config.minGreenSeconds, config.maxGreenSeconds),
            i
        });
    }

    int remainingGreenSeconds = config.totalCycleSeconds;
    while (!roadsByPriority.empty()) {
        const QueueEntry selected = roadsByPriority.top();
        roadsByPriority.pop();

        if (remainingGreenSeconds < config.minGreenSeconds) {
            break;
        }

        const int allocatedGreenSeconds =
            std::min(selected.desiredGreenSeconds, remainingGreenSeconds);
        SignalPhasePlan phase;
        phase.roadId = selected.road->roadId;
        phase.roadName = selected.road->name;
        phase.priorityScore = selected.priorityScore;
        phase.allocatedGreenSec = allocatedGreenSeconds;
        phase.expectedCleared = estimateClearedVehicles(*selected.road, allocatedGreenSeconds);
        phase.hasEmergency = selected.emergencyCount > 0;
        plan.phases.push_back(phase);

        plan.totalGreenSec += allocatedGreenSeconds;
        remainingGreenSeconds -= allocatedGreenSeconds;
    }

    if (plan.phases.size() > 1) {
        const long long yellowSeconds =
            static_cast<long long>(plan.phases.size() - 1) * config.yellowSeconds;
        const long long cycleSeconds = plan.totalGreenSec + yellowSeconds;
        if (yellowSeconds > std::numeric_limits<int>::max()
            || cycleSeconds > std::numeric_limits<int>::max()) {
            throw std::overflow_error("scheduled cycle duration exceeds supported range");
        }
        plan.totalYellowSec = static_cast<int>(yellowSeconds);
    }
    plan.totalCycleSec = plan.totalGreenSec + plan.totalYellowSec;
    return plan;
}

void GreedyScheduler::printSchedulePlan(const SchedulePlan& plan) {
    const std::ios::fmtflags savedFlags = std::cout.flags();
    const std::streamsize savedPrecision = std::cout.precision();

    std::cout << "[GreedyScheduler] Planned phases: " << plan.phases.size() << "\n";
    if (plan.phases.empty()) {
        std::cout << "  (No queued roads can be scheduled)\n";
    } else {
        std::cout << std::fixed << std::setprecision(2);
        for (std::size_t i = 0; i < plan.phases.size(); ++i) {
            const SignalPhasePlan& phase = plan.phases[i];
            std::cout << "  " << (i + 1) << ". Road #" << phase.roadId
                      << " [" << phase.roadName << "]"
                      << " priority=" << phase.priorityScore
                      << ", green=" << phase.allocatedGreenSec << "s"
                      << ", expected cleared=" << phase.expectedCleared
                      << ", emergency=" << (phase.hasEmergency ? "yes" : "no") << "\n";
        }
    }
    std::cout << "  Green: " << plan.totalGreenSec << "s, Yellow: "
              << plan.totalYellowSec << "s, Cycle: " << plan.totalCycleSec << "s\n";

    std::cout.flags(savedFlags);
    std::cout.precision(savedPrecision);
}

} // namespace traffic
