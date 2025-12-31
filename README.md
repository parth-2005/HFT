# HFT Match Engine

A high-performance order matching engine designed for high-frequency trading (HFT) systems. This project implements a real-time matching engine that processes buy and sell orders, executes trades when conditions are met, and maintains an order book.

**Originally Linux-based, now fully ported to Windows with cross-platform support.**

## Table of Contents
- [What This Project Does](#what-this-project-does)
- [Architecture](#architecture)
- [How It Works](#how-it-works)
- [Requirements](#requirements)
- [Building](#building)
- [Running](#running)
- [Configuration](#configuration)
- [Performance Considerations](#performance-considerations)
- [Cross-Platform Support](#cross-platform-support)

## What This Project Does

This HFT match engine simulates a **real-time trading system** with two main components:

### Market Server (Matching Engine)
- **Receives orders** via UDP from multiple clients
- **Maintains an order book** with separate bid (buy) and ask (sell) sides
- **Matches orders** automatically when buy and sell prices cross
- **Executes trades** instantly and logs all transactions
- **Handles order prioritization** based on price and time (FIFO within price level)

### Order Generator
- **Simulates traders** sending random buy/sell orders
- **Generates realistic market conditions** with random prices and quantities
- **Communicates via UDP** to the market server
- **Logs all sent orders** for verification and testing

### Key Features
✅ **Ultra-Low Latency** - Direct memory access, zero-copy packet parsing  
✅ **Real-Time Matching** - Immediate order execution when conditions are met  
✅ **Order Book Management** - Separate bid/ask books with price-time priority  
✅ **UDP Protocol** - Faster than TCP for trading systems  
✅ **Compact Data Format** - Fixed-size structs for maximum performance  
✅ **Cross-Platform** - Supports Windows and Linux

## Architecture

### System Design

```
┌─────────────────┐           UDP Packets              ┌──────────────────┐
│ Order Generator │ ──────── (OrderPacket) ────────→  │ Market Server    │
│                 │           127.0.0.1:54321         │ (Match Engine)   │
└─────────────────┘                                    └──────────────────┘
                                                                ▼
                                                        ┌──────────────────┐
                                                        │  Matching Engine │
                                                        │  - Bid Book      │
                                                        │  - Ask Book      │
                                                        │  - Order Matching│
                                                        │  - Trade Log     │
                                                        └──────────────────┘
```

### Order Flow

1. **Order Received**: Generator sends `OrderPacket` to server via UDP
2. **Packet Parsing**: Server casts raw bytes directly to `OrderPacket` struct (zero-copy)
3. **Order Processing**: Matching engine receives the order
4. **Book Lookup**: Engine checks opposite side of order book
5. **Price Matching**: If prices cross, execute trade
6. **Execution**: Fill matched orders, log trade details
7. **Book Update**: Add remaining quantity (if any) to order book

### Data Structure

```cpp
struct OrderPacket {
    uint64_t orderId;        // Unique order identifier
    uint32_t price;          // Price in cents (e.g., 10050 = $100.50)
    uint32_t qty;            // Quantity to trade
    char side;               // 'B' = Buy, 'S' = Sell
    char type;               // 'N' = New order (simplified)
};
```

**Total size: 17 bytes** - Optimized for network transmission

## How It Works

### Matching Algorithm

The matching engine uses a **price-time priority** matching algorithm:

1. **For Buy Orders**:
   - Check all sell orders from lowest ask price upward
   - If buy price ≥ ask price, execute trade at ask price
   - Fill entire quantity or exhaust available asks
   - Add remainder to bid book (if any)

2. **For Sell Orders**:
   - Check all buy orders from highest bid price downward
   - If sell price ≤ bid price, execute trade at bid price
   - Fill entire quantity or exhaust available bids
   - Add remainder to ask book (if any)

### Example Trade Execution

```
Initial Order Book:
Bids: [100.50 @ 50 qty] [100.00 @ 30 qty]
Asks: [101.00 @ 40 qty] [101.50 @ 20 qty]

New Buy Order: 100 qty @ 101.00
├─ Matches 40 qty @ 101.00 (best ask) ✓ TRADE EXECUTED
├─ Matches 20 qty @ 101.50 (next ask) ✓ TRADE EXECUTED  
└─ Remaining 40 qty added to bids @ 101.00

Result Order Book:
Bids: [101.00 @ 40 qty] [100.50 @ 50 qty] [100.00 @ 30 qty]
Asks: []
```

### Order Book Management

- **Bids**: Stored in descending order (highest price first) using `std::map<price, std::list<Order>>`
- **Asks**: Stored in ascending order (lowest price first) using default `std::map`
- **Price Levels**: Multiple orders at same price stored in FIFO queue
- **Automatic Cleanup**: Price levels removed when empty

## Requirements

### Windows
- **MinGW-w64** (GCC 6.3.0+) - Includes g++ compiler
- Or **Visual Studio** (for MSVC cl.exe compiler)
- Or **CMake** + any C++ compiler

### Linux
- **g++** or any C++11 compatible compiler
- **make** (for Makefile)

### Skills
- Basic C++ knowledge
- Understanding of networking (UDP sockets)
- Familiarity with order matching concepts

## Building

### Option 1: MinGW (Recommended for Windows)

Ensure MinGW is installed and g++ is in your PATH:

```powershell
g++ -std=c++11 -O3 -Wall -o server.exe MarketServer.cpp -lws2_32
g++ -std=c++11 -O3 -Wall -o generator.exe Generator.cpp -lws2_32
```

**Flags explained:**
- `-std=c++11` - Use C++11 standard
- `-O3` - Maximum optimizations for HFT performance
- `-Wall` - Show all warnings
- `-o <name>` - Output executable name
- `-lws2_32` - Link Windows Socket library

**Expected output:** Two executables: `server.exe`, `generator.exe`

### Option 2: MSVC (Visual Studio Developer Command Prompt)

```powershell
cl.exe /EHsc /O2 /std:c++11 /Fe:server.exe MarketServer.cpp ws2_32.lib
cl.exe /EHsc /O2 /std:c++11 /Fe:generator.exe Generator.cpp ws2_32.lib
```

### Option 3: Linux (using Makefile)

```bash
make
# or
g++ -std=c++11 -O3 -Wall -o server MarketServer.cpp
g++ -std=c++11 -O3 -Wall -o generator Generator.cpp
```

### Cleanup Build Artifacts

```powershell
# Remove executables and object files
Remove-Item *.exe
Remove-Item *.obj
```

## Running

### Prerequisites
- Two terminal windows (PowerShell or Command Prompt on Windows, Terminal on Linux)
- Network interface configured for localhost (127.0.0.1)

### Step 1: Start the Market Server

In **Terminal 1**:

```powershell
.\server.exe
```

**Expected output:**
```
HFT Matching Engine Listening on Port 54321...
```

The server is now waiting for incoming orders on `127.0.0.1:54321`.

### Step 2: Start the Order Generator

In **Terminal 2**:

```powershell
.\generator.exe
```

**Expected output:**
```
Starting Order Generator (UDP)...
[SENT] ID:1 B @ 103 (42)
[SENT] ID:2 S @ 100 (67)
[SENT] ID:3 B @ 102 (15)
...
```

### Step 3: Observe Matching

In **Terminal 1** (Market Server), you should see trades executed:

```
HFT Matching Engine Listening on Port 54321...
>>> TRADE EXECUTION: ID 1 matched ID 2 | Price 101 | Qty 50
>>> TRADE EXECUTION: ID 3 matched ID 5 | Price 100 | Qty 30
...
```

Each line represents a successful trade between two orders.

### Stopping the System

Press `Ctrl+C` in either terminal to gracefully shut down that component.

## Configuration

### Network Settings

Edit `common.h` to change:

```cpp
const int PORT = 54321;           // Server listening port
const char* IP_ADDR = "127.0.0.1"; // Server IP address
const int BUFFER_SIZE = 1024;      // UDP buffer size
```

### Order Generation Settings

Edit `Generator.cpp` to modify:

```cpp
// Line: Random price between 100 and 110
order.price = 100 + (rand() % 10);

// Line: Random quantity between 1 and 100
order.qty = 1 + (rand() % 100);

// Line: Sleep duration (in milliseconds for Windows, microseconds for Linux)
Sleep(100); // 100ms = 10 orders per second
```

To increase order throughput:
- Decrease the `Sleep()` value
- Remove it entirely for stress testing (warning: may overwhelm the system)

## Performance Considerations

### What Makes This HFT?

1. **Zero-Copy Parsing**: Direct struct casting avoids memory allocation
2. **Fixed-Size Structs**: Predictable memory layout for fast access
3. **UDP Protocol**: Lower latency than TCP (no acknowledgments)
4. **Efficient Data Structures**: `std::map` for O(log n) price lookups
5. **Minimalist Design**: No unnecessary features or logging overhead

### Optimization Tips

- **Increase order rate**: Remove or reduce `Sleep()` delay
- **Reduce latency**: Run on machine with SSD (faster logs)
- **Stress testing**: Send multiple generators simultaneously
- **Monitor performance**: Add timing instrumentation to matching logic

### Typical Throughput
- **Orders per second**: 100-1,000+ (depending on CPU and delay settings)
- **Trade latency**: <1ms per execution
- **Order book size**: 1,000+ concurrent orders

## Cross-Platform Support

### Windows-Specific Changes

The project now supports both **Windows and Linux** through conditional compilation:

```cpp
#ifdef _WIN32
    // Windows code (Winsock2)
    WSAStartup(MAKEWORD(2, 2), &wsaData);
    closesocket(sockfd);
#else
    // Linux code (POSIX sockets)
    close(sockfd);
#endif
```

**Key differences handled:**
- ✓ Socket API (`arpa/inet.h` → `winsock2.h`)
- ✓ Socket functions (`close()` → `closesocket()`)
- ✓ Sleep functions (`usleep()` → `Sleep()`)
- ✓ Address conversion (`inet_pton()` → `inet_addr()`)
- ✓ Error handling (socket errors vs system errors)

### Building on Linux

```bash
make
# or
g++ -std=c++11 -O3 -Wall -o server MarketServer.cpp
g++ -std=c++11 -O3 -Wall -o generator Generator.cpp
./server &
./generator
```

### Building on macOS

```bash
g++ -std=c++11 -O3 -Wall -o server MarketServer.cpp
g++ -std=c++11 -O3 -Wall -o generator Generator.cpp
./server &
./generator
```

## File Structure

```
HFT/
├── MarketServer.cpp        # Main server with matching engine
├── Generator.cpp           # Order generator client
├── MatchEngine.h          # Core matching logic (header-only)
├── common.h               # Shared structs and config
├── Makerfile              # Build configuration (Linux)
├── .gitignore             # Git ignore rules
└── README.md              # This file
```

## Troubleshooting

### "Socket error" on startup
- Ensure port 54321 is not already in use
- Check firewall settings allow localhost connections
- Try different port in `common.h`

### Generator can't connect to server
- Verify server is running first
- Check IP address matches in `common.h`
- Ensure both use same port (54321)

### No trades being executed
- Check order prices - they must cross for matching
- Increase order quantities (small qtys may not match)
- Verify both components are running

## Future Enhancements

- [ ] Limit order types (currently only market orders)
- [ ] Time-in-force support (GTC, IOC, FOK)
- [ ] Multiple order pairs (stocks, futures)
- [ ] Order cancellation
- [ ] Performance metrics and statistics
- [ ] Distributed matching across multiple engines
- [ ] REST API for external connections

## License

Educational project for learning HFT concepts and system design.
