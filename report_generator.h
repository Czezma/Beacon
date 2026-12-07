#ifndef REPORT_GENERATOR_H
#define REPORT_GENERATOR_H
#include "stats.h" // For BurstStats struct.
#include <iostream> // For std::ostream (terminal and file output).
#include <string>
#include <unordered_map> // To group summary stats by target name.
#include <vector>

// Represents a single parsed row (one target burst) from a Beacon CSV log.
struct CsvRecord {

    // Timestamp string and hour (0-23) for morning vs. evening comparison.
    std::string timestamp;
    int hour = 0;

    // Target details from the CSV row.
    std::string target;
    std::string ip;
    unsigned short port = 0;

    // Packet loss, min/avg/max RTT, and jitter for this burst.
    BurstStats stats{};
};

// Aggregated packet loss, latency, and jitter statistics for a single target across all logged bursts.
struct TargetSummary {

    // Target IPv4 address so the report can display Name (IP).
    std::string ip;

    // totalBursts: All rows recorded for this target (used for avg loss).
    // validBursts: Rows with at least one successful ping (used for avg RTT/jitter).
    // lossEvents: Number of bursts with packet loss > 0%.
    int totalBursts = 0;
    int validBursts = 0;
    int lossEvents = 0;

    // Running sums and min/max peaks across the session.
    // minMs and maxMs start at -1.0 until a valid burst is found.
    double lossPctSum = 0.0;
    double maxLossPct = 0.0;
    double avgMsSum = 0.0;
    double jitterMsSum = 0.0;
    double minMs = -1.0;
    double maxMs = -1.0;
};

// LOADCSV (function prototype):
// Opens a Beacon .csv file, skips the header row,
// and parses each valid line into a CsvRecord.
std::vector<CsvRecord> loadCsv(const std::string& filename);

// SUMMARIZERECORDS (function prototype):
// Loops through all parsed CSV records and totals up
// packet loss, latency, and jitter for each target.
std::unordered_map<std::string, TargetSummary> summarizeRecords(const std::vector<CsvRecord>& records);

// PRINTREPORT (function prototype):
// Formats and prints the full summary report to any std::ostream
// (either std::cout for the terminal or std::ofstream for a .txt file).
void printReport(std::ostream& out, const std::vector<CsvRecord>& records, const std::unordered_map<std::string, TargetSummary>& summaries);

// GENERATEREPORT (function prototype):
// Loads the .csv file, prints the report to the terminal,
// and saves a copy to a _report.txt file.
bool generateReport(std::string filename);

#endif