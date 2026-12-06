#include <iostream>
#include <iomanip>
#include <vector>
#include <cstdlib> // For EXIT_FAILURE (program failed).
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
    
    // Display ping results title.
    printBar(25);
    centerText("TCP SYN PING RESULTS:", 25, std::cout);
    printBar(25);

    // Holds the RTT ms results. 
    std::vector<double> results{};

    // Iterates 
    int pingCounter = 0;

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
        // Restart count for each target.
        pingCounter = 0;

        for (const double RTT_ms : results) {
        
            // Print each result. Counter resets after each endpoint burst is done. 
            std::cout << (++pingCounter) << ". " << std::fixed << std::setprecision(2) << RTT_ms << " ms" << std::endl;
            printBar(20);
        } 

        BurstStats stats = calculateStats(results);

        // If ping failed,
        if (stats.minMs < 0 || stats.lossPct == 100.0) {

            // Display that it failed and was unreachable.
            std::cout << "Loss: " << stats.lossPct << "% | Min/Avg/Max/Jitter: N/A (unreachable)\n";
        } else {

        // Display the successful burst data after each target burst is over.
        std::cout << "Loss: " << stats.lossPct << "% |  Min: " 
                  << stats.minMs << " ms" << " | Avg: " << stats.avgMs << " ms" 
                  << " | Max: " << stats.maxMs << " ms" << " | Jitter: " << stats.jitterMs << " ms\n";
        }
    }

    // Close the Windows Socket.
    cleanUpNetwork();

    return 0;
} // End of main.