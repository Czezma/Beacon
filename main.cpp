#include <iostream>
#include <chrono> // For tracking RTT (Round-Trip Time).
#include <iomanip>
#include <string>
#include "utilities.h" // Helpful formatting functions.
// Windows (MinGW g++):
#include <winsock2.h>  // Windows Sockets API
#include <ws2tcpip.h> // TCP/IP helper functions

// WAN target IPs.
const char CLOUDFLARE_IP[8] = "1.1.1.1";
const char GOOGLE_IP[8] = "8.8.8.8";

// LAN target IP (default/generic IPv4 home network gateway).
const char DEFAULT_GATEWAY_IP[12] = "192.168.1.1";

/* TCPPING: Opens a TCP socket using the provided target 
   IP and port, attempts to ping the target, and returns 
   Round-Trip Time (RTT) in millisecond format. */
double tcpPing(const std::string& ip, int port) {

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

        // Returnf fail state.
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

int main(int argc, char* argv[]) {

    // Struct for Windows
    // to store all details
    // of Winsock implementation.
    WSADATA wsa; 

    // Initialize Winsock v2.2.
    // MAKEWORD: The version.
    // WSA: Reference to the Winsock struct.

    // If the startup fails,
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        
        std::cerr << "Failed to start up Windows Socket. Please try running the program again.\n";
        return -1;
    }

    // Display ping results title.
    printBar(25);
    centerText("TCP PING RESULTS:", 25);
    printBar(25);

    // Try pinging Cloudflare, Google, and router/default gateway.
    double cloudFlareRTT = tcpPing(CLOUDFLARE_IP, 443);
    double googleRTT = tcpPing(GOOGLE_IP, 443);
    double defaultGatewayRTT = tcpPing(DEFAULT_GATEWAY_IP, 80);

    // If each respective TCP handshake is successful,
    // print the results.
    if (cloudFlareRTT != -1.0) {
        std::cout << "1.1.1.1:443 -> " << std::fixed << std::setprecision(2) << cloudFlareRTT << " ms\n";
    } else {
        std::cout << "TCP handshake with " << CLOUDFLARE_IP << " (1.1.1.1:443) failed. No connection was made, please try again.\n";
    }

    if (googleRTT != -1.0) {
        std::cout << "8.8.8.8:443 -> " << std::fixed << std::setprecision(2) << googleRTT << " ms\n";
    } else {
        std::cout << "TCP handshake with " << GOOGLE_IP << " (8.8.8.8:443) failed. No connection was made, please try again.\n";
    }

    if (defaultGatewayRTT != -1.0) {
        std::cout << "192.168.1.1:80 -> " << std::fixed << std::setprecision(2) <<  defaultGatewayRTT << " ms\n";
    } else {
        std::cout << "TCP handshake with " << DEFAULT_GATEWAY_IP << " (192.168.1.1:80) failed. No connection was made, please try again.\n";
    }

    // Clear Winsock data.
    WSACleanup();

    return 0;
} // End of main.