# Beacon - TCP Network Latency & Packet Loss Monitor

Beacon is a command-line application written in C++ designed to monitor ISP latency, jitter, and packet loss over time using TCP probes.

This project grew out of troubleshooting intermittent evening packet loss and jitter on a home internet connection that daytime technician speed tests missed. Rather than relying solely on ICMP ping, which routers and ISPs often deprioritize or rate-limit, Beacon measures TCP handshake round-trip times (RTT) over the same data path as normal traffic.

## Features

- [x] TCP handshake RTT probing (IPv4)
- [x] High-resolution timing with `std::chrono::steady_clock`
- [x] Reusable terminal formatting utilities (`std::ostream`-based)
- [ ] Multi-probe bursts (min, avg, max, packet loss %, and jitter)
- [ ] Non-blocking sockets with configurable per-probe timeouts
- [ ] Scheduled long-term monitoring loop
- [ ] CSV logging for raw probe history
- [ ] Automated summary report generation (including time-of-day comparisons)
- [ ] Cross-platform Linux/POSIX socket support

## Architecture

- `main.cpp` - Initializes Winsock, runs TCP probes (`tcpPing`) against target IPv4 endpoints (`1.1.1.1:443`, `8.8.8.8:443`, and `192.168.1.1:80`), and prints formatted RTT results.
- `utilities.h` / `utilities.cpp` - Reusable CLI formatting helpers (`printBar`, `centerText`) accepting any `std::ostream` to support both terminal output and future `.txt` report export.

## Technologies

- C++ (C++17)
- Winsock2 (`ws2_32`)
- Git

## Project Status

Beacon is currently in active development (started December 2026).

## Purpose

The goal of Beacon is to build practical experience with C++ network programming, socket APIs, and precision timing while creating a useful diagnostic tool for documenting real-world ISP connection issues.

## Build & Run

Compile with `g++` (MinGW on Windows, C++17 or newer):

```powershell
g++ -std=c++17 -Wall -Wextra *.cpp -lws2_32 -o beacon.exe