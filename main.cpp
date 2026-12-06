#include <algorithm> // Makes loop bounds easier to manage. 
#include <iostream>
#include <iomanip>
#include <vector>
#include "prober.h" // For TCP ping/prober function.
#include "utilities.h" // Helpful formatting functions.

// WAN target IPs.
const char CLOUDFLARE_IP[8] = "1.1.1.1";
const char GOOGLE_IP[8] = "8.8.8.8";

// LAN target IP (default/generic IPv4 home network gateway).
const char LOCAL_GATEWAY_IP[12] = "192.168.1.1";

int main(int argc, char* argv[]) {

    // Open the Windows Socket.
    initNetwork();

    /* TARGET_IP VECTOR */
    // Holds individual IP targets and their respective
    // attributes inside a vector to loop through.
    std::vector<Target> targets = {

        {"Cloudflare", CLOUDFLARE_IP, 443},

        {"Google", GOOGLE_IP, 443},

        // NOTE: localGateway Uses HTTP here because consumer gateways (like mine)
        // rarely bind HTTPS due to avoid self-signed cert issues on private IPs. 
        {"LocalGateway", LOCAL_GATEWAY_IP, 80}
    };
    
    // Display ping results title.
    printBar(25);
    centerText("TCP PING RESULTS:", 25);
    printBar(25);

    std::vector<double> results{};

    int start = 0;

    // Loop through the target IPs and send TCP bursts.
    for (const Target& target : targets) {

        results = tcpBurst(target, 20);

        std::cout << "**" << target.ip << "**: \n";

        // Restart count for each target.
        start = 0;

        for (const double RTT_ms : results) {
        
            std::cout << (++start) << ". " << std::fixed << std::setprecision(2) << RTT_ms << " ms" << std::endl;
        } 
    }
    
    // Close the Windows Socket.
    cleanUpNetwork();

    return 0;
} // End of main.