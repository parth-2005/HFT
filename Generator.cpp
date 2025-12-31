/**
 * @file Generator.cpp
 * @brief Order Generator - Simulates order flow to the matching engine
 * 
 * This program:
 * 1. Connects to the server via UDP
 * 2. Generates random buy/sell orders
 * 3. Sends orders to the market server for matching
 * 4. Simulates realistic trading patterns for testing
 * 
 * Order Generation Pattern:
 * - Random side: 50% Buy, 50% Sell
 * - Random price: $100.00 - $100.09 (tight 9-cent spread)
 * - Random quantity: 1-100 units per order
 * - Frequency: 10 orders per second (100ms delay between orders)
 * 
 * Compilation:
 *   Windows (MinGW): g++ -std=c++11 -O3 -Wall -o generator.exe Generator.cpp -lws2_32
 *   Linux:          g++ -std=c++11 -O3 -Wall -o generator Generator.cpp
 */

#include <iostream>
#include <cstring>
#include <cstdlib>
#include <ctime>

// Platform-specific includes for socket operations
#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #include <windows.h>
    #pragma comment(lib, "ws2_32.lib")
#else
    #include <arpa/inet.h>
    #include <unistd.h>
#endif

#include "common.h"

/**
 * @brief Initializes the client socket and connects to the server
 * @return The client socket file descriptor
 * 
 * Steps:
 * 1. Create a UDP socket
 * 2. Configure the destination address (server)
 * 3. Prepare for sending packets
 */
#ifdef _WIN32
SOCKET initializeClientSocket() {
    SOCKET clientSocket = socket(AF_INET, SOCK_DGRAM, 0);
    
    if (clientSocket == INVALID_SOCKET) {
        std::cerr << "ERROR: Failed to create socket. Error code: " 
                  << WSAGetLastError() << std::endl;
        WSACleanup();
        exit(1);
    }

    std::cout << "✓ Client socket created successfully" << std::endl;
    return clientSocket;
}
#else
int initializeClientSocket() {
    int clientSocket = socket(AF_INET, SOCK_DGRAM, 0);
    
    if (clientSocket < 0) {
        perror("ERROR: Failed to create socket");
        exit(1);
    }

    std::cout << "✓ Client socket created successfully" << std::endl;
    return clientSocket;
}
#endif

/**
 * @brief Generate a random trading order
 * @return An OrderPacket with randomized fields
 * 
 * Creates realistic trading conditions:
 * - Random order ID (incremented externally)
 * - 50/50 buy vs sell orders
 * - Prices in tight range ($100.00 - $100.09) to encourage matching
 * - Variable quantities (1-100 units)
 */
OrderPacket generateRandomOrder(uint64_t orderId) {
    OrderPacket order;
    
    order.orderId = orderId;
    
    // 50% chance of Buy, 50% chance of Sell
    order.side = (rand() % 2 == 0) ? 'B' : 'S';
    
    // Generate price in cents: 10000 to 10009 (i.e., $100.00 to $100.09)
    // This tight spread encourages order matching and simulates realistic trading
    order.price = 10000 + (rand() % 10);
    
    // Generate random quantity: 1 to 100 units
    order.qty = 1 + (rand() % 100);
    
    // Order type (currently only supports 'N' for New)
    order.type = 'N';
    
    return order;
}

/**
 * @brief Display formatted order information
 * @param order The order to display
 */
void displayOrderInfo(const OrderPacket& order) {
    std::cout << "[SENT] ID:" << order.orderId 
              << " | Side:" << order.side 
              << " | Price:$" << (order.price / 100) << "." 
              << (order.price % 100) 
              << " | Qty:" << order.qty << std::endl;
}

/**
 * @brief Main generator loop - Create and send orders
 * 
 * Continuously:
 * 1. Generate a random order
 * 2. Send to the market server
 * 3. Log the sent order
 * 4. Wait before sending the next order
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

    // Initialize client socket
#ifdef _WIN32
    SOCKET clientSocket = initializeClientSocket();
#else
    int clientSocket = initializeClientSocket();
#endif

    // Configure server address for sending packets
    struct sockaddr_in serverAddress;
    memset(&serverAddress, 0, sizeof(serverAddress));
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);
    
    // Convert IP address string to network format
#ifdef _WIN32
    serverAddress.sin_addr.s_addr = inet_addr(IP_ADDR);
    if (serverAddress.sin_addr.s_addr == INADDR_NONE) {
        std::cerr << "ERROR: Invalid IP address: " << IP_ADDR << std::endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }
#else
    if (inet_pton(AF_INET, IP_ADDR, &serverAddress.sin_addr) <= 0) {
        perror("ERROR: Invalid IP address");
        close(clientSocket);
        return 1;
    }
#endif

    // Seed random number generator
    srand(time(0));
    uint64_t orderIdCounter = 1;

    // Print startup message
    std::cout << "\n========================================" << std::endl;
    std::cout << "  ORDER GENERATOR - CLIENT START" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "Target Server: " << IP_ADDR << ":" << PORT << std::endl;
    std::cout << "Order Generation Rate: 10 orders/sec" << std::endl;
    std::cout << "========================================\n" << std::endl;

    // ========================================================================
    // MAIN GENERATOR LOOP - SEND ORDERS
    // ========================================================================

    while (true) {
        // Generate a new random order
        OrderPacket generatedOrder = generateRandomOrder(orderIdCounter++);

        // Send the order packet to the server
#ifdef _WIN32
        int bytesSent = sendto(
            clientSocket, 
            (const char*)&generatedOrder, 
            sizeof(generatedOrder), 
            0,
            (struct sockaddr*)&serverAddress, 
            sizeof(serverAddress)
        );
        
        if (bytesSent == SOCKET_ERROR) {
            std::cerr << "ERROR: Send failed. Error code: " 
                      << WSAGetLastError() << std::endl;
            break;
        }
#else
        int bytesSent = sendto(
            clientSocket, 
            &generatedOrder, 
            sizeof(generatedOrder), 
            0,
            (struct sockaddr*)&serverAddress, 
            sizeof(serverAddress)
        );
        
        if (bytesSent < 0) {
            perror("ERROR: Send failed");
            break;
        }
#endif

        // Display the order that was sent
        displayOrderInfo(generatedOrder);

        // Delay before sending next order
        // 100ms = 10 orders per second (typical for testing)
        // Reduce or remove for stress testing
#ifdef _WIN32
        Sleep(100);  // 100 milliseconds
#else
        usleep(100000);  // 100,000 microseconds = 100 milliseconds
#endif
    }

    // ========================================================================
    // CLEANUP (never reached in normal operation)
    // ========================================================================

#ifdef _WIN32
    closesocket(clientSocket);
    WSACleanup();
#else
    close(clientSocket);
#endif

    return 0;
}