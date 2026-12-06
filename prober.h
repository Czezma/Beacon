#ifndef PROBER_H
#define PROBER_H
#include <string>
#include <vector>
#include "stats.h"

// Holds the attributes of target IPv4 address.
struct Target {

    // Holds target name.
    std::string name;

    // Holds target IP.
    std::string ip;

    // unsigned short limit is 16 bit (2^16 - 1), like ports (65535).
    unsigned short port; 
};

/* TCPPING (function prototype): Opens a TCP socket using the provided target 
   IP and port, attempts to ping the target, and returns 
   Round-Trip Time (RTT) in millisecond format. */
double tcpPing(const std::string& ip, int port);

/* TCPBURST (function prototype): Ping a list of target IPs with the provided port, and returns
   the respective millisecond RTT info for each target inside a vector of type double. */
std::vector<double> tcpBurst(const Target& target, int pingCount);

/* INITNETWORK (function prototype): Open and start up the Windows Socket for TCP connections. */
void initNetwork();

/* CLEANUPNETWORK (function prototype): Close the Windows Socket after use. */
void cleanUpNetwork();
#endif