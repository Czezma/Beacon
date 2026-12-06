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
double tcpPing(const std::string& ip, unsigned short port, int timeoutMs) {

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
        return -1.0;
    }

    // Set the socket to non-blocking 
    // (connect() won't freeze program until 
    // server reply or Windows gives up).

    // 1 = nonBlocking, 0 = blocking. 
    u_long nonBlocking = 1;

    // Returns 0 if successful.
    // FIONBIO = File I/O Non-Blocking I/O: Do not freeze on I/O calls.
    int socketBlockMode = ioctlsocket(sock, FIONBIO, &nonBlocking);

    // If non-blocking mode enable fails,
    if (socketBlockMode != 0) {

        std::cerr << "Winsock blocking mode error: " << WSAGetLastError() << ".\n";
        
        // Close the TCP socket.
        closesocket(sock);

        return -1.0;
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

    // Set the start time (monotonic, immune to NTP or timezone change)
    auto start = std::chrono::steady_clock::now();

    /* CONNECT FUNCTION */
    // Sends a TCP SYN packet to the target IP and port, and waits
    // for it to reply with SYN-ACK.

    // reinterpret_cast converts IPv4 sockaddr_in* to the generic sockaddr* that
    // connect() expects. 
    int result = connect(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));

    /* CONNECT() CASE A: */
    // If TCP connection
    // immediately succeeded 
    // (likely localhost),
    if (result == 0) {

        // Capture the end of the connection timeframe.
        auto end = std::chrono::steady_clock::now();

        // Close the TCP socket.
        closesocket(sock);

        // Round-Trip Time milliseconds: calculate the elapsed time in milliseconds.
        double rtt_ms = std::chrono::duration<double, std::milli>(end - start).count();

        // Return Round-Trip Time. 
        return rtt_ms;
    }

    /* CONNECT() CASE B: */
    // Non-blocking connect() is expected to return
    // WSAEWOULDBLOCK while the TCP handshake is at work.

    /* CONNECT() CASE C: */
    // Any other error means the connection failed immediately.
    if (WSAGetLastError() != WSAEWOULDBLOCK) {

        // Close the TCP socket.
        closesocket(sock);

        // Failure.
        return -1.0;
    }

    /* FD_SET() */
    // Declare buckets of sockets (like a vector of SOCKETS of sorts ¯\_(ツ)_/¯))
    // writeSet: when TCP handshake succeeds.
    // exceptSet: when the connection actively fails (e.g. TCP RST).
    // timeVal: max time for select() to wait, struct.
    fd_set writeSet, exceptSet;
    TIMEVAL timeVal{};

    // Split timeoutMs into whole seconds (tv_sec)
    // and leftover microseconds (tv_usec) so select()
    // handles sub_second timeouts accurately.
    timeVal.tv_sec = timeoutMs / 1000;
    timeVal.tv_usec = (timeoutMs % 1000) * 1000;

    // Empty the buckets just in case.
    FD_ZERO(&writeSet);
    FD_ZERO(&exceptSet);

    // Add the socket to each bucket.
    FD_SET(sock, &writeSet);
    FD_SET(sock, &exceptSet);

    /* SELECT FUNCTION */
    // 0: Optional/ignored parameter for old Unix compatibility.
    // nullptr: for readfds, data is not being read here.
    // &writeSet: pointer to the write bucket.
    // &exceptSet: pointer to error/exception bucket.
    // &timeVal: pointer to timeval struct variable.
    int ready = select(0, nullptr, &writeSet, &exceptSet, &timeVal);

    // If SOCKET_ERROR of some kind, 
    if (ready <= 0) {

        closesocket(sock);
        return -1.0;
    }

    // Ensure select() kept sock in
    // the buckets correctly.
    // This condition is true if sock landed
    // in exceptSet (closed port/TCP RST or network error).
    if (!FD_ISSET(sock, &writeSet)) {

        closesocket(sock);
        return -1.0;
    }

    int soError = 0;
    int optLen = sizeof(soError);

    /* GETSOCKOPT FUNCTION */
    // sock: The socket we're using for TCP connections.
    // SOL_SOCKET: the level of the option we want.
    // SO_ERROR: the option, see if we have errors.
    // reinterpret_cast<char*>: SO_ERROR returns 4-byte int, so had to convert.
    // optLen: Pointer to the size, in bytes, of the optVal buffer. 

    // (Asking Windows for socket's final error code, 0, which 
    // means TCP handshake was a success).
    if ((getsockopt(sock, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&soError), &optLen)) == 0 && soError == 0) {

        // Capture the end of the connection timeframe.
        auto end = std::chrono::steady_clock::now();

        // Close the TCP socket.
        closesocket(sock);
       
        // Round-Trip Time milliseconds: calculate the elapsed time in milliseconds.
        double rtt_ms = std::chrono::duration<double, std::milli>(end - start).count();

        // Return successful RTT data.
        return rtt_ms;
    }

    // If all else fails,
    closesocket(sock);
    return -1.0;
} 

/* TCPBURST: Pings a target IP and returns the respective millisecond RTT 
   info for the target inside a vector of type double. */
std::vector<double> tcpBurst(const Target& target, int pingCount, int timeoutMs) {

    // Prepare a vector to hold TCP burst results.
    std::vector<double> tcpPingStats;

    // Loop through each target's IP and port, sending out TCP SYN for each.
    for (int index = 0; index < pingCount; index++) {

        // Ping the target using its IP and port. 
        double pingResult = tcpPing(target.ip, target.port, timeoutMs);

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