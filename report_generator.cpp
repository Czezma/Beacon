#include "report_generator.h"
#include "utilities.h" // For printBar() and centerText().
#include <fstream> // For reading the .csv and writing the .txt report.
#include <iomanip> // For std::setw, std::fixed, and std::setprecision.
#include <iostream>
#include <sstream> // To split each CSV line by commas.
#include <string>
#include <unordered_map>
#include <vector>

/* LOADCSV: Opens a Beacon .csv file, skips the header row,
   splits each line by commas, and returns all valid rows in a vector. */
std::vector<CsvRecord> loadCsv(const std::string& filename) {

    // Holds all valid parsed rows from the CSV.
    std::vector<CsvRecord> records{};

    // Open the CSV file for reading.
    std::ifstream inFile(filename);

    // If the file fails to open,
    if (!inFile.is_open()) {

        // Display err and exit early.
        std::cerr << "Failed to open CSV file: " << filename << "\n";
        return records;
    }

    std::string line;

    // Read and skip the header row at the top of the CSV.
    if (!std::getline(inFile, line)) {

        return records;
    }

    /* PARSE EACH ROW */
    while (std::getline(inFile, line)) {

        // Remove trailing '\r' if the file uses Windows line endings.
        if (!line.empty() && line.back() == '\r') {

            line.pop_back();
        }

        // Skip empty lines.
        if (line.empty()) {

            continue;
        }

        // Split the line on commas using stringstream.
        std::stringstream ss(line);
        std::string field;
        std::vector<std::string> fields{};

        while (std::getline(ss, field, ',')) {

            fields.push_back(field);
        }

        // Every Beacon CSV row has 10 columns; skip incomplete rows.
        if (fields.size() != 10) {

            continue;
        }

        // Convert string columns into numbers.
        // Wrapped in try/catch so a bad row gets skipped instead of crashing.
        try {

            CsvRecord rec;
            rec.timestamp = fields[0];
            rec.hour = std::stoi(fields[1]);
            rec.target = fields[2];
            rec.ip = fields[3];
            rec.port = static_cast<unsigned short>(std::stoi(fields[4]));
            rec.stats.lossPct = std::stod(fields[5]);
            rec.stats.minMs = std::stod(fields[6]);
            rec.stats.avgMs = std::stod(fields[7]);
            rec.stats.maxMs = std::stod(fields[8]);
            rec.stats.jitterMs = std::stod(fields[9]);

            // Save the valid row to the vector.
            records.push_back(rec);

        } catch (...) {

            // Skip any corrupted line and keep reading.
            continue;
        }
    }

    return records;
}

/* SUMMARIZERECORDS: Groups parsed CSV rows by target name and
   totals up packet loss, latency, and jitter for each target. */
std::unordered_map<std::string, TargetSummary> summarizeRecords(const std::vector<CsvRecord>& records) {

    // Map keyed by target name (e.g. "Cloudflare", "Google", "LocalGateway").
    std::unordered_map<std::string, TargetSummary> summaries;

    // Loop through every row from the CSV.
    for (const CsvRecord& rec : records) {

        // Grab (or create) the summary entry for this target.
        TargetSummary& summary = summaries[rec.target];

        summary.ip = rec.ip;
        summary.totalBursts++;
        summary.lossPctSum += rec.stats.lossPct;

        // Track the worst single-burst packet loss seen.
        if (rec.stats.lossPct > summary.maxLossPct) {

            summary.maxLossPct = rec.stats.lossPct;
        }

        // Count how many bursts had any packet loss at all.
        if (rec.stats.lossPct > 0.0) {

            summary.lossEvents++;
        }

        // Only include RTT and jitter if the burst had valid pings (not -1.0 sentinel).
        if (rec.stats.avgMs >= 0.0) {

            summary.validBursts++;
            summary.avgMsSum += rec.stats.avgMs;
            summary.jitterMsSum += rec.stats.jitterMs;

            // Update overall min RTT (set directly on the first valid burst).
            if (summary.minMs < 0.0 || rec.stats.minMs < summary.minMs) {

                summary.minMs = rec.stats.minMs;
            }

            // Update overall max RTT (set directly on the first valid burst).
            if (summary.maxMs < 0.0 || rec.stats.maxMs > summary.maxMs) {

                summary.maxMs = rec.stats.maxMs;
            }
        }
    }

    return summaries;
}

/* PRINTREPORT: Prints session info, per-target stats, and a Morning vs. Evening
   WAN comparison to any std::ostream (terminal or .txt file). */
void printReport(std::ostream& out, const std::vector<CsvRecord>& records, const std::unordered_map<std::string, TargetSummary>& summaries) {

    int width = 95;

    // Display report title.
    out << "\n";
    printBar(width, out);
    centerText("BEACON - DIAGNOSTIC SUMMARY REPORT", width, out);
    printBar(width, out);

    // If there are no records to report, exit early.
    if (records.empty()) {

        out << "No valid burst records found.\n";
        printBar(width, out);
        return;
    }

    // Display session time span and total logged rows.
    out << "Session Start : " << records.front().timestamp << "\n";
    out << "Session End   : " << records.back().timestamp << "\n";
    out << "Total Bursts  : " << records.size() << " target bursts logged\n\n";

    /* PER-TARGET SUMMARY */
    out << "PER-TARGET SUMMARY\n";
    printBar(width, out);

    // Loop through each target in the map.
    // pair.first = target name, pair.second = TargetSummary struct.
    for (const auto& pair : summaries) {

        std::string targetName = pair.first;
        const TargetSummary& summary = pair.second;

        // Calculate overall average packet loss for this target.
        double avgLoss = 0.0;

        if (summary.totalBursts > 0) {

            avgLoss = summary.lossPctSum / summary.totalBursts;
        }

        out << std::left << std::setw(14) << targetName
            << std::setw(16) << ("(" + summary.ip + ")") << " | "
            << std::right << std::fixed << std::setprecision(2)
            << "Bursts: " << std::setw(4) << summary.totalBursts << " | "
            << "Loss Events: " << std::setw(4) << summary.lossEvents << " | "
            << "Avg Loss: " << std::setw(6) << avgLoss << "% | "
            << "Peak Loss: " << std::setw(6) << summary.maxLossPct << "%\n";

        // If at least one burst succeeded, print latency and jitter averages.
        if (summary.validBursts > 0) {

            double avgRtt = summary.avgMsSum / summary.validBursts;
            double avgJitter = summary.jitterMsSum / summary.validBursts;

            out << std::string(30, ' ') << " | "
                << "Min: " << std::setw(6) << summary.minMs << " ms | "
                << "Avg: " << std::setw(6) << avgRtt << " ms | "
                << "Peak Max: " << std::setw(6) << summary.maxMs << " ms | "
                << "Avg Jit: " << std::setw(6) << avgJitter << " ms\n";
        } else {

            out << std::string(30, ' ') << " | Unreachable across all logged bursts\n";
        }
    }

    /* MORNING VS. EVENING WAN COMPARISON */
    // Morning: 06:00 - 11:59 | Evening: 18:00 - 23:59 (WAN targets only).
    int morningBursts = 0;
    int morningValid = 0;
    double morningLossSum = 0.0;
    double morningAvgSum = 0.0;
    double morningJitSum = 0.0;

    int eveningBursts = 0;
    int eveningValid = 0;
    double eveningLossSum = 0.0;
    double eveningAvgSum = 0.0;
    double eveningJitSum = 0.0;

    for (const CsvRecord& rec : records) {

        // Skip LocalGateway so this compares ISP/WAN performance only.
        if (rec.target == "LocalGateway") {

            continue;
        }

        // Morning window (6 AM - 11:59 AM).
        if (rec.hour >= 6 && rec.hour <= 11) {

            morningBursts++;
            morningLossSum += rec.stats.lossPct;

            if (rec.stats.avgMs >= 0.0) {

                morningValid++;
                morningAvgSum += rec.stats.avgMs;
                morningJitSum += rec.stats.jitterMs;
            }
        } else if (rec.hour >= 18 && rec.hour <= 23) {

            // Evening window (6 PM - 11:59 PM).
            eveningBursts++;
            eveningLossSum += rec.stats.lossPct;

            if (rec.stats.avgMs >= 0.0) {

                eveningValid++;
                eveningAvgSum += rec.stats.avgMs;
                eveningJitSum += rec.stats.jitterMs;
            }
        }
    }

    out << "\nWAN TIME-OF-DAY COMPARISON (Morning 06:00-11:59 vs. Evening 18:00-23:59)\n";
    printBar(width, out);

    // Print Morning WAN line.
    out << std::left << std::setw(24) << "Morning WAN (06-11)" << " | ";

    if (morningBursts == 0) {

        out << "No data recorded\n";
    } else {

        out << std::right << std::fixed << std::setprecision(2)
            << "Bursts: " << std::setw(4) << morningBursts << " | "
            << "Avg Loss: " << std::setw(6) << (morningLossSum / morningBursts) << "%";

        if (morningValid > 0) {

            out << " | Avg RTT: " << std::setw(6) << (morningAvgSum / morningValid) << " ms"
                << " | Avg Jit: " << std::setw(6) << (morningJitSum / morningValid) << " ms\n";
        } else {

            out << " | Unreachable\n";
        }
    }

    // Print Evening WAN line.
    out << std::left << std::setw(24) << "Evening WAN (18-23)" << " | ";

    if (eveningBursts == 0) {

        out << "No data recorded\n";
    } else {

        out << std::right << std::fixed << std::setprecision(2)
            << "Bursts: " << std::setw(4) << eveningBursts << " | "
            << "Avg Loss: " << std::setw(6) << (eveningLossSum / eveningBursts) << "%";

        if (eveningValid > 0) {

            out << " | Avg RTT: " << std::setw(6) << (eveningAvgSum / eveningValid) << " ms"
                << " | Avg Jit: " << std::setw(6) << (eveningJitSum / eveningValid) << " ms\n";
        } else {

            out << " | Unreachable\n";
        }
    }

    printBar(width, out);
}

/* GENERATEREPORT: Loads the .csv file, summarizes the data, prints the
   report to the terminal, and writes a matching _report.txt file. */
bool generateReport(std::string filename) {

    // Add the .csv extension if it isn't there.
    if (filename.size() < 4 || filename.substr(filename.size() - 4) != ".csv") {

        filename += ".csv";
    }

    // Load all valid rows from the CSV file.
    std::vector<CsvRecord> records = loadCsv(filename);

    // If no valid records were loaded, exit early.
    if (records.empty()) {

        std::cerr << "No valid records found in " << filename << ".\n";
        return false;
    }

    // Group and total up stats per target.
    std::unordered_map<std::string, TargetSummary> summaries = summarizeRecords(records);

    // Print report to the terminal.
    printReport(std::cout, records, summaries);

    // Build the .txt report filename (e.g. "auth.csv" -> "auth_report.txt").
    std::string reportFileName = filename.substr(0, filename.size() - 4) + "_report.txt";
    std::ofstream outFile(reportFileName);

    // If the report file fails to open,
    if (!outFile.is_open()) {

        std::cerr << "Failed to create report file: " << reportFileName << "\n";
        return false;
    }

    // Write the same report into the .txt file.
    printReport(outFile, records, summaries);

    std::cout << "\nReport saved to: " << reportFileName << "\n";

    return true;
}