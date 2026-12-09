#include "waiting_time.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

namespace traffic {

// ---------------------------------------------------------------------------
// Internal helpers
// ---------------------------------------------------------------------------

namespace {

/**
 * @brief Estimate total waiting seconds accumulated by all vehicles on a road
 *        given a fixed green budget for that road.
 *
 * The first vehicle departs after @p timeBeforeGreen seconds (the time the
 * signal was red while other roads were served).  Subsequent vehicles depart
 * at intervals of 1/saturationFlowPerSec seconds.  Every vehicle that is NOT
 * cleared during this phase is counted as waiting the entire green window plus
 * @p timeBeforeGreen seconds (they remain queued into the next cycle).
 *
 * @param road              Road whose queue is being evaluated.
 * @param greenSeconds      Green budget allocated to this road in this cycle.
 * @param timeBeforeGreen   Accumulated cycle time before this road turns green.
 * @param[out] clearedCount Number of vehicles dequeued during this phase.
 * @return Total wait seconds summed across all vehicles on this road.
 */
double computeRoadWaitTotal(const Road& road,
                             int greenSeconds,
                             double timeBeforeGreen,
                             int& clearedCount) {
    const int queueSize = road.queuedCount();
    if (queueSize == 0) {
        clearedCount = 0;
        return 0.0;
    }

    // Number of vehicles that can be cleared during the green phase.
    const double dischargeable =
        std::floor(static_cast<double>(greenSeconds) * road.saturationFlowPerSec);
    const int cleared =
        std::min(queueSize, static_cast<int>(std::max(0.0, dischargeable)));
    clearedCount = cleared;

    double totalWait = 0.0;

    // Cleared vehicles: each vehicle i (0-indexed) departs at:
    //   timeBeforeGreen + (i+1) / saturationFlowPerSec
    // Its waiting time is that departure time (the signal was red until green).
    if (road.saturationFlowPerSec > 0.0) {
        for (int i = 0; i < cleared; ++i) {
            const double departureTime =
                timeBeforeGreen + (static_cast<double>(i + 1) / road.saturationFlowPerSec);
            totalWait += departureTime;
        }
    }

    // Vehicles not cleared wait the full red-before + green window and are
    // still queued.  Count their accrued wait for this cycle window.
    const int uncleared = queueSize - cleared;
    if (uncleared > 0) {
        const double fullWindowWait = timeBeforeGreen + static_cast<double>(greenSeconds);
        totalWait += fullWindowWait * static_cast<double>(uncleared);
    }

    return totalWait;
}

/**
 * @brief Validate scheduler timing parameters used in wait-time evaluation.
 */
void validateConfig(const SchedulerConfig& config) {
    if (config.totalCycleSeconds < 0
        || config.minGreenSeconds <= 0
        || config.maxGreenSeconds < config.minGreenSeconds
        || config.yellowSeconds < 0) {
        throw std::invalid_argument("scheduler timing configuration is invalid");
    }
}

/**
 * @brief Validate road saturation flow before dividing by it.
 */
void validateRoadFlow(const Road& road) {
    if (!std::isfinite(road.saturationFlowPerSec) || road.saturationFlowPerSec <= 0.0) {
        throw std::invalid_argument("road saturation flow must be finite and positive");
    }
}

/**
 * @brief Compute the maximum wait time (rounded up to whole seconds) experienced
 *        by any vehicle on a served road during a green window.
 */
int computeRoadMaxWait(const Road& road,
                       int greenSeconds,
                       double timeBeforeGreen,
                       int cleared) {
    const int queueSize = road.queuedCount();
    if (queueSize <= 0) {
        return 0;
    }

    if (cleared >= queueSize && road.saturationFlowPerSec > 0.0) {
        const double clearanceDuration = std::min(
            static_cast<double>(greenSeconds),
            static_cast<double>(cleared) / road.saturationFlowPerSec);
        return static_cast<int>(std::ceil(timeBeforeGreen + clearanceDuration));
    }

    return static_cast<int>(
        std::ceil(timeBeforeGreen + static_cast<double>(greenSeconds)));
}

/**
 * @brief Match a scheduled phase to an unscheduled road index, preferring an exact
 *        (roadId, roadName) match and falling back to roadId when name is omitted.
 */
std::size_t findUnscheduledRoadIndex(const Intersection& intersection,
                                     const SignalPhasePlan& phase,
                                     const std::vector<bool>& scheduledRoads) {
    for (std::size_t i = 0; i < intersection.roads.size(); ++i) {
        if (!scheduledRoads[i]
            && intersection.roads[i].roadId == phase.roadId
            && intersection.roads[i].name == phase.roadName) {
            return i;
        }
    }
    if (phase.roadName.empty()) {
        for (std::size_t i = 0; i < intersection.roads.size(); ++i) {
            if (!scheduledRoads[i] && intersection.roads[i].roadId == phase.roadId) {
                return i;
            }
        }
    }
    return intersection.roads.size();
}

/**
 * @brief Clamp a value into [lo, hi], returning lo when lo > hi.
 */
int clamp(int value, int lo, int hi) {
    if (lo > hi) return lo;
    if (value < lo) return lo;
    if (value > hi) return hi;
    return value;
}

} // namespace

// ---------------------------------------------------------------------------
// Fixed-Time evaluation
// ---------------------------------------------------------------------------

WaitingStats WaitingTimeAnalyzer::evaluateFixedTime(const Intersection& intersection,
                                                    const SchedulerConfig& config) {
    validateConfig(config);
    WaitingStats stats;

    const int roadCount = static_cast<int>(intersection.roads.size());
    if (roadCount == 0) {
        return stats;
    }

    // Each road receives an equal share of the total green budget.
    const int greenPerRoad = clamp(
        config.totalCycleSeconds / roadCount,
        config.minGreenSeconds,
        config.maxGreenSeconds);

    double totalWait = 0.0;
    int totalVehicles = 0;
    int maxWait = 0;

    for (int roadIdx = 0; roadIdx < roadCount; ++roadIdx) {
        const Road& road = intersection.roads[static_cast<std::size_t>(roadIdx)];
        validateRoadFlow(road);

        // In a round-robin schedule the road at position i waits for all
        // preceding roads' green windows plus i yellow intervals.
        const double timeBeforeGreen =
            static_cast<double>(roadIdx) * greenPerRoad
            + static_cast<double>(roadIdx) * config.yellowSeconds;

        int cleared = 0;
        const double roadWait =
            computeRoadWaitTotal(road, greenPerRoad, timeBeforeGreen, cleared);

        totalWait += roadWait;
        totalVehicles += road.queuedCount();

        if (road.queuedCount() > 0) {
            maxWait = std::max(
                maxWait,
                computeRoadMaxWait(road, greenPerRoad, timeBeforeGreen, cleared));
        }
    }

    stats.totalVehicles = totalVehicles;
    stats.totalWaitSeconds = totalWait;
    stats.averageWaitSeconds =
        (totalVehicles > 0) ? (totalWait / static_cast<double>(totalVehicles)) : 0.0;
    stats.maxWaitSeconds = maxWait;
    return stats;
}

// ---------------------------------------------------------------------------
// Greedy evaluation
// ---------------------------------------------------------------------------

WaitingStats WaitingTimeAnalyzer::evaluateGreedy(const Intersection& intersection,
                                                 const SchedulePlan& plan,
                                                 const SchedulerConfig& config) {
    validateConfig(config);
    WaitingStats stats;

    if (plan.phases.empty()) {
        // No scheduled phases; count all vehicles as still waiting the full
        // cycle with no service.
        for (const Road& road : intersection.roads) {
            validateRoadFlow(road);
            stats.totalVehicles += road.queuedCount();
        }
        stats.maxWaitSeconds =
            (stats.totalVehicles > 0) ? config.totalCycleSeconds : 0;
        stats.totalWaitSeconds =
            static_cast<double>(stats.totalVehicles) * config.totalCycleSeconds;
        stats.averageWaitSeconds =
            (stats.totalVehicles > 0)
                ? (stats.totalWaitSeconds / static_cast<double>(stats.totalVehicles))
                : 0.0;
        return stats;
    }

    double accumulatedTime = 0.0; // time elapsed before the current phase turns green
    double totalWait = 0.0;
    int totalVehicles = 0;
    int maxWait = 0;

    std::vector<bool> scheduledRoads(intersection.roads.size(), false);
    for (std::size_t i = 0; i < plan.phases.size(); ++i) {
        const SignalPhasePlan& phase = plan.phases[i];
        if (phase.allocatedGreenSec <= 0) {
            throw std::invalid_argument("green duration must be positive");
        }

        const std::size_t matchedIdx =
            findUnscheduledRoadIndex(intersection, phase, scheduledRoads);
        if (matchedIdx < intersection.roads.size()) {
            scheduledRoads[matchedIdx] = true;
            const Road& road = intersection.roads[matchedIdx];
            validateRoadFlow(road);

            int cleared = 0;
            const double roadWait = computeRoadWaitTotal(
                road, phase.allocatedGreenSec, accumulatedTime, cleared);

            totalWait += roadWait;
            totalVehicles += road.queuedCount();

            if (road.queuedCount() > 0) {
                maxWait = std::max(
                    maxWait,
                    computeRoadMaxWait(road, phase.allocatedGreenSec, accumulatedTime, cleared));
            }
        }

        // Advance time: green phase + yellow clearance (no yellow after last phase).
        accumulatedTime += static_cast<double>(phase.allocatedGreenSec);
        if (i + 1 < plan.phases.size()) {
            accumulatedTime += static_cast<double>(config.yellowSeconds);
        }
    }

    // Vehicles on roads that received no phase this cycle waited the full
    // cycle duration.
    for (std::size_t r = 0; r < intersection.roads.size(); ++r) {
        if (!scheduledRoads[r]) {
            const Road& road = intersection.roads[r];
            validateRoadFlow(road);
            const int count = road.queuedCount();
            if (count > 0) {
                const double cycleDuration = accumulatedTime; // total cycle elapsed
                totalWait += cycleDuration * static_cast<double>(count);
                totalVehicles += count;
                maxWait = std::max(maxWait, static_cast<int>(std::ceil(cycleDuration)));
            }
        }
    }

    stats.totalVehicles = totalVehicles;
    stats.totalWaitSeconds = totalWait;
    stats.averageWaitSeconds =
        (totalVehicles > 0) ? (totalWait / static_cast<double>(totalVehicles)) : 0.0;
    stats.maxWaitSeconds = maxWait;
    return stats;
}

// ---------------------------------------------------------------------------
// Comparison
// ---------------------------------------------------------------------------

StrategyComparison WaitingTimeAnalyzer::compare(const Intersection& intersection,
                                                const SchedulePlan& plan,
                                                const SchedulerConfig& config) {
    StrategyComparison result;
    result.fixedTime = evaluateFixedTime(intersection, config);
    result.greedy    = evaluateGreedy(intersection, plan, config);

    if (result.fixedTime.averageWaitSeconds > 0.0) {
        result.improvementPercent =
            ((result.fixedTime.averageWaitSeconds - result.greedy.averageWaitSeconds)
             / result.fixedTime.averageWaitSeconds)
            * 100.0;
    } else {
        result.improvementPercent = 0.0;
    }

    return result;
}

// ---------------------------------------------------------------------------
// Report printing
// ---------------------------------------------------------------------------

void WaitingTimeAnalyzer::printReport(const StrategyComparison& report) {
    const std::ios::fmtflags savedFlags = std::cout.flags();
    const std::streamsize savedPrecision = std::cout.precision();
    std::cout << std::fixed << std::setprecision(2);

    // -----------------------------------------------------------------------
    // Header
    // -----------------------------------------------------------------------
    std::cout << "\n";
    std::cout << "============================================================\n";
    std::cout << "          TRAFFIC STATISTICS REPORT                         \n";
    std::cout << "============================================================\n";

    // -----------------------------------------------------------------------
    // Fixed-Time stats
    // -----------------------------------------------------------------------
    std::cout << "\n--- Fixed-Time (Round-Robin) Strategy ---\n";
    std::cout << "  Total vehicles evaluated : " << report.fixedTime.totalVehicles << "\n";
    std::cout << "  Total wait time          : "
              << report.fixedTime.totalWaitSeconds << " s\n";
    std::cout << "  Average wait time        : "
              << report.fixedTime.averageWaitSeconds << " s\n";
    std::cout << "  Maximum wait time        : "
              << report.fixedTime.maxWaitSeconds << " s\n";

    // Congestion level for fixed-time
    const double fixedAvg = report.fixedTime.averageWaitSeconds;
    std::string fixedCongestion;
    if (fixedAvg < 20.0)       fixedCongestion = "LOW";
    else if (fixedAvg < 45.0)  fixedCongestion = "MODERATE";
    else if (fixedAvg < 90.0)  fixedCongestion = "HIGH";
    else                       fixedCongestion = "SEVERE";
    std::cout << "  Congestion level         : " << fixedCongestion << "\n";

    // -----------------------------------------------------------------------
    // Greedy stats
    // -----------------------------------------------------------------------
    std::cout << "\n--- Greedy (Priority-Based) Strategy ---\n";
    std::cout << "  Total vehicles evaluated : " << report.greedy.totalVehicles << "\n";
    std::cout << "  Total wait time          : "
              << report.greedy.totalWaitSeconds << " s\n";
    std::cout << "  Average wait time        : "
              << report.greedy.averageWaitSeconds << " s\n";
    std::cout << "  Maximum wait time        : "
              << report.greedy.maxWaitSeconds << " s\n";

    // Congestion level for greedy
    const double greedyAvg = report.greedy.averageWaitSeconds;
    std::string greedyCongestion;
    if (greedyAvg < 20.0)       greedyCongestion = "LOW";
    else if (greedyAvg < 45.0)  greedyCongestion = "MODERATE";
    else if (greedyAvg < 90.0)  greedyCongestion = "HIGH";
    else                        greedyCongestion = "SEVERE";
    std::cout << "  Congestion level         : " << greedyCongestion << "\n";

    // -----------------------------------------------------------------------
    // Comparison summary
    // -----------------------------------------------------------------------
    std::cout << "\n--- Comparison Summary ---\n";
    std::cout << "  Average wait  Fixed-Time : " << report.fixedTime.averageWaitSeconds << " s\n";
    std::cout << "  Average wait  Greedy     : " << report.greedy.averageWaitSeconds << " s\n";

    if (report.improvementPercent > 0.0) {
        std::cout << "  Greedy improvement       : "
                  << report.improvementPercent << " % faster\n";
        std::cout << "  Verdict: Greedy strategy REDUCES average waiting time.\n";
    } else if (report.improvementPercent < 0.0) {
        std::cout << "  Greedy overhead          : "
                  << (-report.improvementPercent) << " % slower\n";
        std::cout << "  Verdict: Fixed-Time strategy performs better for this load.\n";
    } else {
        std::cout << "  Verdict: Both strategies produce equal average waiting time.\n";
    }

    std::cout << "============================================================\n";

    std::cout.flags(savedFlags);
    std::cout.precision(savedPrecision);
}

} // namespace traffic
