/**
 * @file MarketServer.cpp
 * @brief HFT Market Server - UDP-based order matching engine
 * 
 * This program:
 * 1. Binds to a UDP socket on localhost:54321
 * 2. Waits for incoming order packets from clients
 * 3. Processes each order through the matching engine
 * 4. Executes trades when prices cross
 * 5. Maintains the order book for future matching
 * 
 * Compilation:
 *   Windows (MinGW): g++ -std=c++11 -O3 -Wall -o server.exe MarketServer.cpp -lws2_32
 *   Linux:          g++ -std=c++11 -O3 -Wall -o server MarketServer.cpp
 */

#include <iostream>
#include <cstring>

// Platform-specific includes for socket operations
#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
#else
    #include <arpa/inet.h>
    #include <unistd.h>
#endif

#include "common.h"
#include "MatchEngine.h"

/**
 * @brief Initializes the UDP server socket
 * @return The server socket file descriptor
 * 
 * Steps:
 * 1. Create a UDP socket (AF_INET, SOCK_DGRAM)
 * 2. Bind to the configured port on all interfaces (INADDR_ANY)
 * 3. Start listening for incoming packets
 */
#ifdef _WIN32
SOCKET initializeServerSocket() {
    SOCKET serverSocket = socket(AF_INET, SOCK_DGRAM, 0);
    
    if (serverSocket == INVALID_SOCKET) {
        std::cerr << "ERROR: Failed to create socket. Error code: " 
                  << WSAGetLastError() << std::endl;
        WSACleanup();
        exit(1);
    }

    // Configure socket address structure
    struct sockaddr_in serverAddress;
    memset(&serverAddress, 0, sizeof(serverAddress));
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = INADDR_ANY;  // Accept connections on any interface
    serverAddress.sin_port = htons(PORT);         // Convert port to network byte order

    // Bind socket to the specified port
    if (bind(serverSocket, (struct sockaddr*)&serverAddress, sizeof(serverAddress)) == SOCKET_ERROR) {
        std::cerr << "ERROR: Failed to bind socket to port " << PORT 
                  << ". Error code: " << WSAGetLastError() << std::endl;
        closesocket(serverSocket);
        WSACleanup();
        exit(1);
    }

    std::cout << "✓ Server socket initialized successfully" << std::endl;
    return serverSocket;
}
#else
int initializeServerSocket() {
    int serverSocket = socket(AF_INET, SOCK_DGRAM, 0);
    
    if (serverSocket < 0) {
        perror("ERROR: Failed to create socket");
        exit(1);
    }

    // Configure socket address structure
    struct sockaddr_in serverAddress;
    memset(&serverAddress, 0, sizeof(serverAddress));
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = INADDR_ANY;  // Accept connections on any interface
    serverAddress.sin_port = htons(PORT);         // Convert port to network byte order

    // Bind socket to the specified port
    if (bind(serverSocket, (struct sockaddr*)&serverAddress, sizeof(serverAddress)) < 0) {
        perror("ERROR: Failed to bind socket");
        exit(1);
    }

    std::cout << "✓ Server socket initialized successfully" << std::endl;
    return serverSocket;
}
#endif

/**
 * @brief Main server loop
 * 
 * Continuously:
 * 1. Wait for incoming UDP packets
 * 2. Parse the packet as an OrderPacket
 * 3. Send to matching engine for processing
 * 4. Handle any trade executions
 */
int main() {
    // ========================================================================
    // INITIALIZATION
    // ========================================================================
    
#ifdef _WIN32
    // Windows: Initialize Winsock2
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "ERROR: WSAStartup failed" << std::endl;
        return 1;
    }
#endif

    // Initialize UDP server socket
#ifdef _WIN32
    SOCKET serverSocket = initializeServerSocket();
#else
    int serverSocket = initializeServerSocket();
#endif

    // Create the matching engine instance
    MatchingEngine matchingEngine;

    // Buffer for receiving UDP packets
    char receiveBuffer[BUFFER_SIZE];

    // Print startup message
    std::cout << "\n========================================" << std::endl;
    std::cout << "  HFT MATCHING ENGINE - SERVER START" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "Listening on: " << IP_ADDR << ":" << PORT << std::endl;
    std::cout << "Waiting for orders..." << std::endl;
    std::cout << "========================================\n" << std::endl;

    // ========================================================================
    // MAIN SERVER LOOP - PROCESS INCOMING ORDERS
    // ========================================================================

    while (true) {
        struct sockaddr_in clientAddress;
#ifdef _WIN32
        int clientAddressLength = sizeof(clientAddress);
#else
        socklen_t clientAddressLength = sizeof(clientAddress);
#endif

        // Receive packet from client (blocking call)
#ifdef _WIN32
        int bytesReceived = recvfrom(
            serverSocket, 
            receiveBuffer, 
            BUFFER_SIZE, 
            0,
            (struct sockaddr*)&clientAddress, 
            &clientAddressLength
        );
#else
        ssize_t bytesReceived = recvfrom(
            serverSocket, 
            receiveBuffer, 
            BUFFER_SIZE, 
            0,
            (struct sockaddr*)&clientAddress, 
            &clientAddressLength
        );
#endif

        // Process valid packets
        if (bytesReceived > 0) {
            // Verify packet size matches exactly one OrderPacket
            if (bytesReceived == sizeof(OrderPacket)) {
                // ZERO-COPY OPTIMIZATION: Cast buffer directly to OrderPacket struct
                // This avoids allocating new memory and copying data, crucial for HFT performance
                OrderPacket* incomingOrder = reinterpret_cast<OrderPacket*>(receiveBuffer);
                
                // Process the order through the matching engine
                // This may execute trades if prices cross
                matchingEngine.process(*incomingOrder);
            } else {
                // Malformed packet - wrong size
                std::cerr << "⚠ WARNING: Received malformed packet (size: " 
                          << bytesReceived << " bytes, expected: " 
                          << sizeof(OrderPacket) << " bytes)" << std::endl;
            }
        }
    }

    // ========================================================================
    // CLEANUP (never reached in normal operation, but included for completeness)
    // ========================================================================

#ifdef _WIN32
    closesocket(serverSocket);
    WSACleanup();
#else
    close(serverSocket);
#endif

    return 0;
}