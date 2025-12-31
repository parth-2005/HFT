/**
 * @file MatchEngine.h
 * @brief Core order matching engine with order book management
 * 
 * This header implements the MatchingEngine class which maintains separate
 * bid (buy) and ask (sell) order books and executes trades when prices cross.
 * 
 * Algorithm: Price-Time Priority
 * - Orders are matched by price level (best price first)
 * - Within a price level, orders are matched FIFO (first in, first out)
 * - Trades execute immediately when prices cross
 */

#ifndef MATCHING_ENGINE_H
#define MATCHING_ENGINE_H

#include <iostream>
#include <map>
#include <list>
#include <algorithm>
#include "common.h"

/**
 * @struct Order
 * @brief Internal order representation (unpacked from network packet)
 */
struct Order {
    uint64_t id;           ///< Order identifier
    uint32_t price;        ///< Price in cents
    uint32_t qty;          ///< Remaining quantity to fill
    char side;             ///< 'B' for Buy, 'S' for Sell
};

/**
 * @class MatchingEngine
 * @brief High-performance order matching engine with order book
 * 
 * Maintains two separate order books:
 * - Bids (Buy orders): Sorted by descending price (highest first)
 * - Asks (Sell orders): Sorted by ascending price (lowest first)
 * 
 * Within each price level, orders are maintained as a FIFO list for time priority.
 */
class MatchingEngine {
private:
    /// Buy orders organized by price (descending): highest price first
    /// Using std::greater<uint32_t> to reverse sort order
    std::map<uint32_t, std::list<Order>, std::greater<uint32_t>> bidBook;
    
    /// Sell orders organized by price (ascending): lowest price first
    /// Using default std::less for normal sort order
    std::map<uint32_t, std::list<Order>> askBook;

public:
    /**
     * @brief Process incoming order packet
     * @param orderPacket The order to process from the network
     * 
     * This function:
     * 1. Converts network packet to internal Order format
     * 2. Routes order to appropriate matching function (buy or sell)
     * 3. Executes matches or buffers remaining quantity
     */
    void process(const OrderPacket& orderPacket) {
        // Convert network format to internal Order structure
        Order internalOrder = {
            orderPacket.orderId,
            orderPacket.price,
            orderPacket.qty,
            orderPacket.side
        };

        // Route to buy or sell matching logic
        if (internalOrder.side == 'B') {
            matchBuyOrder(internalOrder);
        } else if (internalOrder.side == 'S') {
            matchSellOrder(internalOrder);
        }
    }

    /**
     * @brief Process incoming buy order
     * @param buyOrder The buy order to match against asks
     * 
     * Algorithm:
     * 1. While buy order has remaining quantity AND ask book is not empty:
     *    - Get the best (lowest) ask price
     *    - If buy price >= ask price: execute trade
     *    - Else: stop matching (no prices cross)
     * 2. If quantity remains: add to bid book for future matching
     */
    void matchBuyOrder(Order& buyOrder) {
        // Try to match against all available sell orders
        while (buyOrder.qty > 0 && !askBook.empty()) {
            // Get the best ask (lowest price)
            auto bestAskLevel = askBook.begin();
            uint32_t bestAskPrice = bestAskLevel->first;
            auto& sellOrdersAtPrice = bestAskLevel->second;

            // If this buy price is too low, no more matches possible
            if (buyOrder.price < bestAskPrice) {
                break;
            }

            // Match this buy order against sell orders at this price level
            executeMatch(buyOrder, sellOrdersAtPrice, bestAskLevel, askBook);
        }

        // Add any remaining unmatched quantity to the bid book
        if (buyOrder.qty > 0) {
            bidBook[buyOrder.price].push_back(buyOrder);
        }
    }

    /**
     * @brief Process incoming sell order
     * @param sellOrder The sell order to match against bids
     * 
     * Algorithm:
     * 1. While sell order has remaining quantity AND bid book is not empty:
     *    - Get the best (highest) bid price
     *    - If sell price <= bid price: execute trade
     *    - Else: stop matching (no prices cross)
     * 2. If quantity remains: add to ask book for future matching
     */
    void matchSellOrder(Order& sellOrder) {
        // Try to match against all available buy orders
        while (sellOrder.qty > 0 && !bidBook.empty()) {
            // Get the best bid (highest price)
            auto bestBidLevel = bidBook.begin();
            uint32_t bestBidPrice = bestBidLevel->first;
            auto& buyOrdersAtPrice = bestBidLevel->second;

            // If this sell price is too high, no more matches possible
            if (sellOrder.price > bestBidPrice) {
                break;
            }

            // Match this sell order against buy orders at this price level
            executeMatch(sellOrder, buyOrdersAtPrice, bestBidLevel, bidBook);
        }

        // Add any remaining unmatched quantity to the ask book
        if (sellOrder.qty > 0) {
            askBook[sellOrder.price].push_back(sellOrder);
        }
    }

private:
    /**
     * @brief Execute a trade between two orders
     * @tparam BookType The type of order book (map with orders)
     * @tparam IterType The iterator type for the price level
     * @param incomingOrder The order being matched (will be modified)
     * @param bookOrderList FIFO list of orders at this price level
     * @param bookLevel Iterator to the price level in the order book
     * @param book Reference to the order book (bid or ask)
     * 
     * This function:
     * 1. Matches the incoming order with the first book order (FIFO)
     * 2. Reduces quantities for both orders
     * 3. Removes fully filled orders from the book
     * 4. Cleans up empty price levels
     * 5. Logs the trade execution
     */
    template <typename BookType, typename IterType>
    void executeMatch(Order& incomingOrder, 
                     std::list<Order>& bookOrderList, 
                     IterType bookLevel, 
                     BookType& book) {
        // Get the first order at this price level (time priority - FIFO)
        Order& bookOrder = bookOrderList.front();
        
        // Calculate fill quantity (minimum of both orders)
        uint32_t fillQuantity = std::min(incomingOrder.qty, bookOrder.qty);

        // Log the trade execution
        std::cout << ">>> TRADE EXECUTION: ID " << incomingOrder.id 
                  << " matched ID " << bookOrder.id 
                  << " | Price " << bookLevel->first 
                  << " | Qty " << fillQuantity << "\n";

        // Update remaining quantities for both orders
        incomingOrder.qty -= fillQuantity;
        bookOrder.qty -= fillQuantity;

        // If book order is fully filled, remove it
        if (bookOrder.qty == 0) {
            bookOrderList.pop_front();
            
            // If this price level is now empty, remove it from the book
            if (bookOrderList.empty()) {
                book.erase(bookLevel);
            }
        }
    }
};

#endif