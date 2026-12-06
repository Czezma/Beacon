#ifndef STATS_H
#define STATS_H
#include <vector>

// Holds packet loss and latency statistics from sending a burst of TCP SYN requests.
struct BurstStats {

    // Stats:
    // Loss percentage: % of packets dropped and TCP SYN failures.
    // Minimum ms: Lowest millisecond Round-Trip Time.
    // Average ms: Average millisecond Round-Trip Time.
    // Maximum ms: Maximum millisecond Round-Trip Time.
    // Jitter ms: Ping-to-ping difference in milliseconds.
    double lossPct, minMs, avgMs, maxMs, jitterMs;
};

// CALCULATEPINGJITTER (function prototype): 
// Calculates jitter via mean ping-to-ping difference
// (absolute jump between consecutive pings).
double calculatePingJitter(const std::vector<double>& rtts);

// CALCULATESTATS (function prototype):
// Filters the valid Round-Trip Time entries, computes
// loss percentage, minimum milliseconds, and maximum milliseconds.
// Then, it returns the BurstStats.
BurstStats calculateStats(const std::vector<double>& rawRtts);

#endif