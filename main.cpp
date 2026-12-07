#include <algorithm>
#include <chrono>
#include <iostream>
#include <iomanip>
#include <thread>
#include <vector>
#include <cstdlib> // For EXIT_FAILURE (program failed).
#include "logger.h"
#include "prober.h" // For TCP ping/prober function.
#include "stats.h" // For pkt loss, jitter, min/max/avg ms.
#include "utilities.h" // Helpful formatting functions.

// WAN target IPs.
const char CLOUDFLARE_IP[8] = "1.1.1.1";
const char GOOGLE_IP[8] = "8.8.8.8";

// LAN target IP (default/generic IPv4 home network gateway).
const char LOCAL_GATEWAY_IP[12] = "192.168.1.1";

int main(int argc, char* argv[]) {

    // Open the Windows Socket.
    // If successful, continue on.
    // If not,
    if (!initNetwork()) {

        // Display err and exit early.
        std::cerr << "Failed to start up the Windows Socket. Please try running the program again.\n";
        return EXIT_FAILURE;
    }

    /* TARGET_IP VECTOR */
    // Holds individual IP targets and their respective
    // attributes inside a vector to loop through.
    std::vector<Target> targets = {

        {"Cloudflare", CLOUDFLARE_IP, 443},

        {"Google", GOOGLE_IP, 443},

        // NOTE: localGateway Uses HTTP here because consumer gateways (like mine)
        // rarely bind HTTPS due to avoid self-signed cert issues on private IPs. 
        {"LocalGateway", LOCAL_GATEWAY_IP, 80},
    };
    
    /* PROMPT FOR .CSV, DURATION (IN MIN), AND INTERVALS BETWEEN CYCLES (IN SEC) */
    std::string csvFileName = getStringInput("Please enter the .CSV file name: ");

    int monitoringDuration = getPositiveIntegerInput("Please enter the monitoring duration (minutes): ");

    int interval = getPositiveIntegerInput("Please enter the interval between cycles (seconds): ");

    // Initialize the .csv file.
    initCsvFile(csvFileName);

    // Outer stopwatch, tracks whole session.
    auto monitorStart = std::chrono::steady_clock::now();

    // Display ping results title.
    printBar(95);
    centerText("BEACON - LIVE TCP MONITOR", 95, std::cout);
    printBar(95);

    int cycleCount = 0;

    // While monitoring duration is active, 
    while (std::chrono::steady_clock::now() - monitorStart < std::chrono::minutes(monitoringDuration)) {

        // Inner stopwatch, record cycle start.
        auto cycleStart = std::chrono::steady_clock::now();

        // Set the timestamp so all 3 targets 
        // in this cycle share one timestamp.
        Timestamp timestamp = wallClockTimestamp();

        std::cout << "\n--- Cycle " << (++cycleCount) << " [" << timestamp.formatted << "] ---\n";

        // Holds the RTT ms results. 
        std::vector<double> results{};

        // Loop through the target IPs and send TCP bursts.
        for (const Target& target : targets) {

            // Collect results from 20 pings at the target
            // IP, and 1000 ms timeout between each ping.
            results = tcpBurst(target, 20, 1000);

            std::cout << std::endl;
            printBar(25);
            std::cout << target.name << " (" << target.ip << "): \n";
            printBar(25);
            std::cout << std::endl;

            BurstStats stats = calculateStats(results);

            // Log this cycle's burst information to the .csv file.
            logBurstToCsv(csvFileName, timestamp, target, stats);

            std::cout << std::left << std::setw(13) << target.name
            << std::setw(15) << ("(" + target.ip + ")") << " | "
            << std::right << std::fixed << std::setprecision(2);

            // If the connection completely dropped, 
            if (stats.minMs < 0 || stats.lossPct == 100.0) {

            std::cout << "Loss: " << std::setw(6) << stats.lossPct << "% | Unreachable\n";
            } else {
            
                std::cout << "Loss: " << std::setw(6) << stats.lossPct << "% | "
                << "Min: " << std::setw(6) << stats.minMs << " ms | "
                << "Avg: " << std::setw(6) << stats.avgMs << " ms | "
                << "Max: " << std::setw(6) << stats.maxMs << " ms | "
                << "Jit: " << std::setw(6) << stats.jitterMs << " ms\n";
            }
        } 

        // Find the time left in the cycle interval.
        auto remainingTime = std::chrono::seconds(interval) - (std::chrono::steady_clock::now() - cycleStart);

        // Calculate session time remaining.
        auto sessionRemaining = std::chrono::minutes(monitoringDuration) - (std::chrono::steady_clock::now() - monitorStart);

        // Sleep for the rest of the cycle if there is leftover time.
        if (remainingTime > std::chrono::seconds(0) && sessionRemaining > std::chrono::seconds(0))  {

            // Whichever is smaller, sleep for that time.
            if (sessionRemaining < remainingTime) {

                std::this_thread::sleep_for(sessionRemaining);
            } else {
                std::this_thread::sleep_for(remainingTime);
            }
        }
    }  

    // Close the Windows Socket.
    cleanUpNetwork();

    return 0;
} // End of main.