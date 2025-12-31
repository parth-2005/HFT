/**
 * @file common.h
 * @brief Shared data structures and configuration constants for the HFT matching engine
 * 
 * This header file defines the order packet structure used for network communication
 * and server configuration constants. The OrderPacket is optimized for zero-copy
 * transmission and direct casting from network buffers.
 */

#ifndef COMMON_H
#define COMMON_H

#include <cstdint>

/**
 * @struct OrderPacket
 * @brief Network packet structure for order transmission
 * 
 * This structure is transmitted as raw bytes over UDP. The #pragma pack ensures
 * no padding is added, keeping it exactly 17 bytes for consistent network transmission.
 * 
 * Example:
 *   OrderPacket order;
 *   order.orderId = 12345;
 *   order.price = 10050;  // $100.50 in cents
 *   order.qty = 100;
 *   order.side = 'B';     // Buy order
 *   order.type = 'N';     // New order
 */
#pragma pack(push, 1)
struct OrderPacket {
    uint64_t orderId;        ///< Unique order identifier (64-bit)
    uint32_t price;          ///< Price in cents (e.g., 10050 = $100.50)
    uint32_t qty;            ///< Order quantity in units
    char     side;           ///< Order side: 'B' = Buy, 'S' = Sell
    char     type;           ///< Order type: 'N' = New (currently only type supported)
};
#pragma pack(pop)

// ============================================================================
// NETWORK CONFIGURATION
// ============================================================================

const int PORT = 54321;                    ///< Server listening port
const char* IP_ADDR = "127.0.0.1";         ///< Server IP address (localhost)
const int BUFFER_SIZE = 1024;              ///< UDP receive buffer size in bytes

#endif