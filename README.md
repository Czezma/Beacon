# Beacon - TCP Network Latency & Packet Loss Monitor

Beacon is a command-line application written in C++ designed to monitor ISP latency, jitter, and packet loss over time using TCP probes.

This project grew out of troubleshooting intermittent evening packet loss and jitter on a home internet connection that daytime technician speed tests missed. Rather than relying solely on ICMP ping, which routers and ISPs often deprioritize or rate-limit, Beacon measures TCP handshake round-trip times (RTT) over the same data path as normal traffic.

## Features

- [x] TCP handshake RTT probing (IPv4)
- [x] High-resolution timing with `std::chrono::steady_clock`
- [x] Reusable terminal formatting and input validation utilities (`std::ostream`-based)
- [x] Multi-probe bursts (min, avg, max, packet loss %, and mean ping-to-ping jitter)
- [x] Non-blocking sockets with configurable per-probe timeouts
- [x] Scheduled long-term monitoring loop with configurable duration and cycle intervals
- [x] CSV logging for raw burst history
- [x] Automated summary report generation with `.txt` export and morning vs. evening WAN comparisons
- [ ] Cross-platform Linux/POSIX socket support

## Architecture

Data Flow: `prober` -> `stats` -> `logger` -> `report_generator` -> `main`

- `main.cpp` - Provides the interactive CLI menu to run scheduled TCP monitoring sessions against configured IPv4 targets (`1.1.1.1:443`, `8.8.8.8:443`, and `192.168.1.1:80`) or generate summary reports from existing CSV logs.
- `prober.h` / `prober.cpp` - Encapsulates Winsock2 lifecycle (`initNetwork`, `cleanUpNetwork`), the `Target` struct, non-blocking single-shot TCP handshake RTT measurement (`tcpPing`), and paced multi-ping bursts (`tcpBurst`).
- `stats.h` / `stats.cpp` - Filters valid RTT samples and computes `BurstStats` (packet loss %, min, avg, max, and mean consecutive ping-to-ping jitter) with sentinel handling (`-1.0`) for unreachable targets.
- `logger.h` / `logger.cpp` - Generates wall-clock timestamps (`Timestamp`), initializes CSV headers, and appends per-target burst records after each cycle so data survives unexpected interruptions.
- `report_generator.h` / `report_generator.cpp` - Parses Beacon CSV logs, aggregates per-target summaries using `std::unordered_map`, compares morning vs. evening WAN performance, and outputs formatted reports to both the terminal and a `_report.txt` file.
- `utilities.h` / `utilities.cpp` - Reusable CLI input validation and formatting helpers (`printBar`, `centerText`) accepting any `std::ostream` to support both console output and `.txt` report export.

## Technologies

- C++ (C++17)
- Winsock2 (`ws2_32`)
- Git

## Project Status

Beacon v1.0 is complete (December 2026) and supports live multi-target TCP monitoring, CSV logging, and automated diagnostic report generation.

## Purpose

The goal of Beacon is to build practical experience with C++ network programming, socket APIs, and precision timing while creating a useful diagnostic tool for documenting real-world ISP connection issues.

## Design Decisions

I used TCP `connect()` instead of ICMP to avoid router ICMP deprioritization and rate-limits. The design choice idea clicked from Network+ while running 24hr diagnostic data to show my ISP. The main tradeoff is attempting to probe intermediate ISP hops may fail due to `HTTP 80` and `HTTPS 443` being closed to the public/customers.

For jitter calculation, I chose mean consecutive difference instead of RFC 3550 because RFC 3550's 1/16 smoothing factor under-reports jitter on short 20-probe bursts, while mean consecutive difference compares the RTT of the previous and current packet.

Non-blocking timeout set to `1000 ms` to avoid Windows' ~21s blocking stall and cuts off right before Windows' ~1s TCP `SYN` retry masks single-packet loss.

Used HTTP port `80` for the local gateway vs HTTPS port `443` for WAN endpoints since consumer routers rarely bind HTTPS on private LAN IPs.

Logged one row per target per burst in a tidy CSV format with a shared cycle timestamp and separate `hour` column so the report generator can correlate local gateway health against WAN packet loss and group morning vs. evening traffic without reparsing date strings.

## Known Limitations

- **Windows only:** Networking relies on Winsock2 (`winsock2.h` / `ws2_32`), though socket code is isolated in `prober.cpp` to simplify future POSIX support.
- **IPv4 only:** Uses `AF_INET` and `sockaddr_in`; IPv6 endpoints are not currently supported.
- **TCP endpoints only:** Cannot measure intermediate ISP router hops that drop or refuse TCP SYNs on ports `80`/`443`.
- **Sequential bursts:** Targets are probed one after another within each cycle rather than concurrently across threads.
- **Static target list:** Default targets (`1.1.1.1:443`, `8.8.8.8:443`, `192.168.1.1:80`) are defined in `main.cpp` rather than loaded from CLI flags or a config file.

## Future Improvements

- Cross-platform Linux/POSIX socket support
- Custom target configuration via CLI flags or config file
- Concurrent multi-target probing with `std::thread`

## Build & Run

Compile with `g++` (MinGW on Windows, C++17 or newer):

```powershell
g++ -std=c++17 -Wall -Wextra (Get-ChildItem *.cpp) -lws2_32 -o beacon.exe
```

To build standalone that runs on Windows without C++ dependencies:

```powershell
g++ -std=c++17 -O2 -static (Get-ChildItem *.cpp) -lws2_32 -o beacon.exe
```

Run the program:

```powershell
.\beacon.exe
```
