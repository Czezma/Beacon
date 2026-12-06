#include "prober.h"
#include <iostream> 
#include <chrono> // Track RTT/latency in ms.
#include <thread> // Let's tcpBurst rest to avoid rate-limits. 
#include <winsock2.h>  // Provides Windows Sockets API.
#include <ws2tcpip.h> // TCP/IP helper functions.
#include <vector> // To hold targets and RTT samples.

/* TCPPING: Opens a TCP socket using the provided target 
   IP and port, attempts to ping the target, and returns 
   Round-Trip Time (RTT) in millisecond format. */
double tcpPing(const std::string& ip, unsigned short port) {

    /* SOCKET FUNCTION */
    // AF_INET: IPv4.
    // SOCK_STREAM: TCP.
    // 0: Let OS pick default protocol for 
    // IPv4 + Stream (which is TCP)

    // Create the IPv4 TCP socket. 
    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);
    
    // If creating the TCP socket fails,
    if (sock == INVALID_SOCKET) {

        // Display err and exit early.
        std::cerr << "Failed to create TCP socket. Please try again.\n";
        return -1;
    }

    // C struct representing IPv4 addr + port.
    // Initialize every byte in the struct
    // to zero.
    sockaddr_in addr{};

    // Marks this address struct as IPV4.
    addr.sin_family = AF_INET;

    // HOST TO NETWORK SHORT:
    // Allows routers to read host port num
    // properly.
    addr.sin_port = htons(port);

    // PRESENTATION TO NETWORK:
    // Human-readable text ("1.1.1.1") to
    // raw binary bytes stored inside 
    // addr.sin_addr. 

    // If unsuccessful,
    if (inet_pton(AF_INET, ip.c_str(), &addr.sin_addr) != 1) {

        // Close the TCP socket.
        closesocket(sock);

        // Return fail state.
        return -1.0;
    }

    // Set the start time.
    auto start = std::chrono::steady_clock::now();

    /* CONNECT FUNCTION */
    // Sends a TCP SYN packet to the target IP and port, and waits
    // for it to reply with SYN-ACK.

    // reinterpret_cast converts IPv4 sockaddr_in* to the generic sockaddr* that
    // connect() expects. 
    int result = connect(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));

    // Capture the end of the connection timeframe.
    auto end = std::chrono::steady_clock::now();

    // Close the TCP socket.
    closesocket(sock);

    // If TCP handshake succeeded,
    if (result == 0) {
        // Round-Trip Time milliseconds: calculate the elapsed time in milliseconds.
        double rtt_ms = std::chrono::duration<double, std::milli>(end - start).count();
            
        // Send back to caller.
        return rtt_ms;
    } else {
        // Return fail state.
        return -1.0;
    }
} 

/* TCPBURST: Pings a target IP and returns the respective millisecond RTT 
   info for the target inside a vector of type double. */
std::vector<double> tcpBurst(const Target& target, int pingCount) {

    // Prepare a vector to hold TCP burst results.
    std::vector<double> tcpPingStats;

    // Loop through each target's IP and port, sending out TCP SYN for each.
    for (int index = 0; index < pingCount; index++) {

        // Ping the target using its IP and port. 
        double pingResult = tcpPing(target.ip, target.port);

        if (index < pingCount - 1) {

            // Rest for 250ms to prevent SYN rate-limits.
            // Avoid waiting for very first ping and after 
            // the very last one.
            std::this_thread::sleep_for(std::chrono::milliseconds(250));
        }
        
        // Put the results in the vector.
        tcpPingStats.push_back(pingResult);
    }

    // Return results to call.
    return tcpPingStats;
}

/* INITNETWORK: Open and start up the Windows Socket 
   for TCP connections. True if successful, false if not. */
bool initNetwork() {

    // Struct for Windows
    // to store all details
    // of Winsock implementation.
    WSADATA wsa;

    // Initialize Winsock v2.2.
    // MAKEWORD: The version.
    // WSA: Reference to the Winsock struct.

    // If the startup fails,
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        
        // Exit early.
        return false;
    }

    // Startup successful.
    return true;
}


void cleanUpNetwork() {

    // Clear Winsock data.
    WSACleanup();
}