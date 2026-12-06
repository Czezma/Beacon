# Beacon - TCP Network Latency & Packet Loss Monitor

Beacon is a command-line application written in C++ designed to monitor ISP latency, jitter, and packet loss over time using TCP probes.

This project grew out of troubleshooting intermittent evening packet loss and jitter on a home internet connection that daytime technician speed tests missed. Rather than relying solely on ICMP ping, which routers and ISPs often deprioritize or rate-limit, Beacon measures TCP handshake round-trip times (RTT) over the same data path as normal traffic.

## Features

- [x] TCP handshake RTT probing (IPv4)
- [x] High-resolution timing with `std::chrono::steady_clock`
- [x] Reusable terminal formatting utilities (`std::ostream`-based)
- [x] Multi-probe bursts (min, avg, max, packet loss %, and mean ping-to-ping jitter)
- [x] Non-blocking sockets with configurable per-probe timeouts
- [ ] Scheduled long-term monitoring loop
- [ ] CSV logging for raw probe history
- [ ] Automated summary report generation (including time-of-day comparisons)
- [ ] Cross-platform Linux/POSIX socket support

## Architecture

Data Flow: `prober` -> `stats` -> `main` (formatted output)

- `main.cpp` - Initializes networking, runs multi-ping bursts against configured IPv4 targets (`1.1.1.1:443`, `8.8.8.8:443`, and `192.168.1.1:80`), and prints per-target summaries.
- `prober.h` / `prober.cpp` - Encapsulates Winsock2 lifecycle (`initNetwork`, `cleanUpNetwork`), the `Target` struct, single-shot TCP handshake RTT measurement (`tcpPing`), and paced multi-ping bursts (`tcpBurst`).
- `stats.h` / `stats.cpp` - Filters valid RTT samples and computes `BurstStats` (packet loss %, min, avg, max, and mean consecutive ping-to-ping jitter) with edge-case handling for unreachable targets.
- `utilities.h` / `utilities.cpp` - Reusable CLI formatting helpers (`printBar`, `centerText`) accepting any `std::ostream` to support both terminal output and future `.txt` report export.

## Technologies

- C++ (C++17)
- Winsock2 (`ws2_32`)
- Git

## Project Status

Beacon is currently in active development (started December 2026).

## Purpose

The goal of Beacon is to build practical experience with C++ network programming, socket APIs, and precision timing while creating a useful diagnostic tool for documenting real-world ISP connection issues.

## Design Decisions

I used TCP `connect()` instead of ICMP to avoid router ICMP deprioritization and rate-limits. The design choice idea clicked from Network+ while running 24hr diagnostic data to show my ISP. The main tradeoff is attempting to probe intermediate ISP hops may fail due to `HTTP 80` and `HTTPS 443` being closed to the public/customers. 

For jitter calculation, I chose mean consecutive difference instead of RFC 3550 because RFC 3550's 1/16 smoothing factor under-reports jitter on short 20-probe bursts, while mean consecutive difference compares the RTT of the previous and current packet. 

Non-blocking timeout set to `1000 ms` to avoid Windows' ~21s blocking stall and cuts off right before Windows' ~1s TCP `SYN` retry masks single-packet loss.

Used HTTP port `80` for the local gateway vs HTTPS port `443` for WAN endpoints since consumer routers rarely bind HTTPS on private LAN IPs.

## Build & Run

Compile with `g++` (MinGW on Windows, C++17 or newer):

```powershell
g++ -std=c++17 -Wall -Wextra *.cpp -lws2_32 -o beacon.exe
```

To build a standalone executable that runs on Windows machines without MSYS2/MinGW installed:

```powershell
g++ -std=c++17 -O2 -static *.cpp -lws2_32 -o beacon.exe
```

Run the program:

```powershell
.\beacon.exe
```