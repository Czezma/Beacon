#include "stats.h"
#include <vector>
#include <cmath> // For absolute value (jitter calculation).
#include <algorithm> // To find min and max values in RTTs (std::min/max_element).
#include <numeric> // To find the avg in RTTs (std::reduce).

// CALCULATEPINGJITTER: 
// Calculates jitter via mean ping-to-ping difference
// (absolute jump between consecutive pings).
double calculatePingJitter(const std::vector<double>& rtts) {

    // Must have more than one RTT entry.
    if (rtts.size() < 2) { return 0.0; }

    double diffSum = 0.0;

    // Find the mean ping-to-ping difference by subtracting
    // the previous RTT entry from current RTT entry. 
    for (size_t index = 1; index < rtts.size(); ++index) {

        diffSum += std::abs(rtts[index] - rtts[index - 1]);
    }

    // Calculate the average and return it.
    return diffSum / (rtts.size() - 1);
}

// CALCULATESTATS:
// Filters the valid Round-Trip Time entries, computes
// loss percentage, minimum milliseconds, and maximum milliseconds.
// Then, it returns the BurstStats.
BurstStats calculateStats(const std::vector<double>& rawRtts) {

    // No RTT samples provided; report 100% loss and sentinel values (-1.0) for timing stats.
    if (rawRtts.empty()) {

        return {100.0, -1.0, -1.0, -1.0, -1.0};
    }

    BurstStats pingStats;

    // To hold valid RTT data.
    std::vector<double> validRtts{};

    // Go through all raw RTTs and push those
    // with valid/successful readings into the
    // valid vector.
    for (const double& singleRawRtt : rawRtts) {

        if (singleRawRtt >= 0.0) {

            validRtts.push_back(singleRawRtt);
        }
    }
    
    if (!validRtts.empty()) {

        // Calculate ping jitter. 
        double pingJitter = calculatePingJitter(validRtts);

        // Find the difference between total RTTs and successful RTTs. 
        pingStats.lossPct = (rawRtts.size() - validRtts.size()) / static_cast<double>(rawRtts.size()) * 100.0;

        // Find the min in the vector, dereference the iterator to get value and store it.
        pingStats.minMs = *std::min_element(validRtts.begin(), validRtts.end());

        // Find the avg in the vector by dividing it by its size. 
        pingStats.avgMs = std::reduce(validRtts.begin(), validRtts.end(), 0.0) / static_cast<double>(validRtts.size());

        // Find the max in the vector, dereference the iterator to get value and store it.
        pingStats.maxMs = *std::max_element(validRtts.begin(), validRtts.end());

        // Set jitter ms to already calculated
        // jitter results.
        pingStats.jitterMs = pingJitter;
    } else {

        // All RTT samples failed; report 100% loss and sentinel (-1.0) latency numbers.
        return {100.0, -1.0, -1.0, -1.0, -1.0};
    }

    return pingStats;
}
